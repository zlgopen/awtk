#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include "tkc/raw_hash_table.h"
#include "tkc/time_now.h"
#include "gtest/gtest.h"

enum {
  /* 链长>=HISTOGRAM_TAIL的桶合并到最后一档 */
  HISTOGRAM_TAIL = 17,
};

/* 键是size_t，值是void*，用整数转指针做值，所以不需要值销毁函数。 */
static void* raw_hash_table_test_value(size_t i) {
  return (void*)(uintptr_t)(i * 10 + 1);
}

/* 用rand()拼一个足够随机(碰撞概率可忽略)的64位键。 */
inline static size_t raw_hash_table_test_random_key(void) {
  size_t key = 0;
  int i = 0;
  for (i = 0; i < 5; i++) {
    key = (key << 15) | (size_t)(rand() & 0x7fff);
  }
  return key;
}

/* 生成n个互不重复的随机键(随机种子由调用方设置，以便复现)。 */
static void raw_hash_table_test_gen_keys(size_t* keys, size_t n) {
  size_t i = 0;
  size_t bits = 1;
  /* 低bits位放序号，保证n个键一定不重复；高位随机，保证哈希后桶分布仍均匀。 */
  while (bits < sizeof(size_t) * 8 - 1 && ((size_t)1 << bits) < n) {
    bits++;
  }
  for (i = 0; i < n; i++) {
    keys[i] = (raw_hash_table_test_random_key() << bits) | i;
  }
}

/* 依次加入n个键值，并校验元素个数逐个加1。 */
static void raw_hash_table_test_add_keys(tk_raw_hash_table_t* table, const size_t* keys, size_t n) {
  size_t i = 0;
  for (i = 0; i < n; i++) {
    ASSERT_EQ(tk_raw_hash_table_add(table, keys[i], raw_hash_table_test_value(i)), RET_OK);
    ASSERT_EQ(table->size, i + 1);
  }
}

/* 依次获取n个键并核对值。 */
static void raw_hash_table_test_get_keys(tk_raw_hash_table_t* table, const size_t* keys, size_t n) {
  size_t i = 0;
  for (i = 0; i < n; i++) {
    TK_RAW_HASH_TABLE_ENTRY_VALUE_T value;
    ASSERT_EQ(tk_raw_hash_table_get(table, keys[i], &value), RET_OK);
    ASSERT_EQ(value, raw_hash_table_test_value(i));
  }
}

/* 生成n个确认不在表里的键(命中就重新生成)。 */
static void raw_hash_table_test_gen_miss_keys(tk_raw_hash_table_t* table, size_t* miss_keys,
                                              size_t n) {
  size_t i = 0;
  for (i = 0; i < n; i++) {
    size_t key = 0;
    do {
      key = raw_hash_table_test_random_key();
    } while (tk_raw_hash_table_find(table, key) != NULL);
    miss_keys[i] = key;
  }
}

/* 依次获取n个不存在的键，校验返回RET_NOT_FOUND。 */
static void raw_hash_table_test_get_miss_keys(tk_raw_hash_table_t* table, const size_t* miss_keys,
                                              size_t n) {
  size_t i = 0;
  for (i = 0; i < n; i++) {
    TK_RAW_HASH_TABLE_ENTRY_VALUE_T value;
    ASSERT_EQ(tk_raw_hash_table_get(table, miss_keys[i], &value), RET_NOT_FOUND);
  }
}

/* 命中查找的比较次数：定位到桶后线性扫描，直到命中为止。sq_sum返回平方和，用来估计标准误差。 */
static size_t raw_hash_table_test_count_hit_probes(tk_raw_hash_table_t* table, const size_t* keys,
                                                   size_t n, uint64_t* sq_sum) {
  size_t i = 0;
  size_t comparisons = 0;
  for (i = 0; i < n; i++) {
    size_t j = 0;
    size_t size = 0;
    size_t probes = 0;
    size_t index = tk_raw_hash_table_bucket_index(table, keys[i]);
    tk_raw_hash_table_bucket_t bucket = table->buckets[index];

    for (j = 0, size = TK_RAW_DARRAY_SIZE(bucket); j < size; j++) {
      probes++;
      if (bucket[j].key == keys[i]) {
        break;
      }
    }
    /**
     * 键一定在这个桶里：没找到说明桶下标和add时算得不一致，
     * 扫完整个桶的次数会把平均值带偏。函数有返回值用不了ASSERT，只能用EXPECT。 
     */
    EXPECT_LT(j, size);
    comparisons += probes;
    *sq_sum += (uint64_t)probes * (uint64_t)probes;
  }
  return comparisons;
}

/* 未命中查找的比较次数：必须扫完整个桶。sq_sum返回平方和，用来估计标准误差。 */
static size_t raw_hash_table_test_count_miss_probes(tk_raw_hash_table_t* table,
                                                    const size_t* miss_keys, size_t n,
                                                    uint64_t* sq_sum) {
  size_t i = 0;
  size_t comparisons = 0;
  for (i = 0; i < n; i++) {
    size_t index = tk_raw_hash_table_bucket_index(table, miss_keys[i]);
    size_t probes = TK_RAW_DARRAY_SIZE(table->buckets[index]);

    comparisons += probes;
    *sq_sum += (uint64_t)probes * (uint64_t)probes;
  }
  return comparisons;
}

/**
 * 平均值和理论值允许多大偏差：按样本自身的标准误差算(6σ)，容差随采样数n自动缩放。
 * 采样越多容差越小，n调小也不会误报(实测n=1e4时6σ约0.036)，n调大也不会漏判。
 */
static double raw_hash_table_test_probes_tolerance(uint64_t sum, uint64_t sq_sum, size_t n) {
  double mean = 0;
  double var = 0;
  if (n < 2) {
    return 0;
  }
  mean = (double)sum / (double)n;
  var = ((double)sq_sum - (double)n * mean * mean) / (double)(n - 1);
  return 6.0 * sqrt(var / (double)n);
}

/* 统计桶内元素个数的直方图：histogram[k]是恰好有k个元素的桶数，最后一档收拢HISTOGRAM_TAIL个及以上。 */
static void raw_hash_table_test_build_histogram(tk_raw_hash_table_t* table, size_t buckets,
                                                size_t* histogram, size_t* total,
                                                size_t* max_chain) {
  size_t i = 0;
  for (i = 0; i < buckets; i++) {
    size_t size = TK_RAW_DARRAY_SIZE(table->buckets[i]);
    histogram[size < HISTOGRAM_TAIL ? size : HISTOGRAM_TAIL]++;
    if (size > *max_chain) {
      *max_chain = size;
    }
    *total += size;
  }
}

/**
 * 打印桶内元素个数的直方图，并按Poisson(λ=n/桶数)校验每档偏差。
 * 分离链表在均匀哈希下链长近似服从泊松分布，期望有 buckets * e^-λ * λ^k / k! 个桶恰好挂k个元素；
 * 每档打印偏差(以标准差σ=sqrt(期望)计)，并对期望够大的档校验误差不超过6σ。
 */
static void raw_hash_table_test_print_histogram(const size_t* histogram, size_t n, size_t buckets) {
  size_t i = 0;
  size_t max_hist = 0;
  double lambda = (double)n / (double)buckets;
  double p = exp(-lambda); /* P(k=0) = e^-λ */
  double p_sum = 0;        /* P(X < HISTOGRAM_TAIL) */

  for (i = 0; i <= HISTOGRAM_TAIL; i++) {
    if (histogram[i] > max_hist) {
      max_hist = histogram[i];
    }
  }

  printf("bucket size histogram:\n");
  for (i = 0; i <= HISTOGRAM_TAIL; i++) {
    double expected = 0;

    if (i < HISTOGRAM_TAIL) {
      p_sum += p;
      expected = (double)buckets * p;
      p = p * lambda / (double)(i + 1); /* P(k+1) = P(k) * λ / (k+1) */
    } else {
      /**
       * 最后一档是"HISTOGRAM_TAIL个及以上"的合并档：剩下的概率都算在这里。
       * 在概率域累加再乘桶数；直接拿桶数减前面各档的期望，浮点误差会算出负数(实测-4.66e-10)。 
       */
      expected = (double)buckets * (1.0 - p_sum);
      if (expected < 0) {
        /* 尾档概率小到1e-20，负数是浮点误差，不是真的期望。 */
        expected = 0;
      }
    }

    if (0 != histogram[i]) {
      static const char* frac_blocks[8] = {"", "▏", "▎", "▍", "▌", "▋", "▊", "▉"};
      size_t j = 0;
      size_t full = 0, frac = 0;
      size_t units = histogram[i] * 50 * 8 / max_hist;

      if (0 == units) {
        units = 1;
      }
      full = units / 8;
      frac = units % 8;
      printf("  %2s%2u |", HISTOGRAM_TAIL == i ? ">=" : "", (uint32_t)i);
      for (j = 0; j < full; j++) {
        printf("█");
      }
      if (frac > 0) {
        printf("%s", frac_blocks[frac]);
      }
      printf(" %u (%.4f%%)", (uint32_t)histogram[i],
             (double)histogram[i] * 100.0 / (double)buckets);
      /* 期望太小的档σ太小，偏差没有意义，不打印。 */
      if (expected >= 1.0) {
        printf(" dev=%+.2fσ", ((double)histogram[i] - expected) / sqrt(expected));
      }
      printf("\n");
    }

    /* 期望过小的档受随机涨落影响大，不校验。 */
    if (i < HISTOGRAM_TAIL && expected >= 5.0) {
      double diff = fabs((double)histogram[i] - expected);

      ASSERT_LE(diff, 6.0 * sqrt(expected) + 1.0);
    }
  }
}

/* 由Poisson(λ)估计最大链长上界：出现链长超过它的桶数期望小于1e-6。 */
static size_t raw_hash_table_test_max_chain_bound(double lambda, size_t buckets) {
  double p = exp(-lambda); /* P(k=0) */
  double cdf = 0;          /* P(X<=k) */
  size_t k = 0;
  for (k = 0; k < 64; k++) {
    cdf += p; /* 累加到P(X<=k) */
    if ((double)buckets * (1.0 - cdf) < 1e-6) {
      break;
    }
    p = p * lambda / (double)(k + 1); /* P(k+1) = P(k) * λ / (k+1) */
  }
  return k;
}

/* 插入随机键后打印桶内元素个数的分布，并测量插入和获取n个键的耗时。 */
TEST(RawHashTable, bucket_distribution_and_perf) {
  const size_t n = 1000000;
  size_t buckets = 0;
  double lambda = 0; /* 既是负载因子，也是泊松分布参数 */
  double probes_per_hit = 0, probes_per_miss = 0;
  double probes_tolerance = 0; /* 按样本的标准误差算，随n自动缩放 */
  size_t comparisons = 0, miss_comparisons = 0;
  uint64_t hit_sq_sum = 0, miss_sq_sum = 0;
  size_t *keys = NULL, *miss_keys = NULL;
  size_t histogram[HISTOGRAM_TAIL + 1] = {0};
  size_t total = 0, max_chain = 0;
  uint64_t start = 0, end = 0;
  tk_raw_hash_table_t table;
  unsigned seed = (unsigned)time(NULL);

  start = time_now_us();
  ASSERT_EQ(tk_raw_hash_table_init(&table, n, NULL), RET_OK);
  end = time_now_us();

  buckets = TK_RAW_HASH_TABLE_BUCKET_COUNT(&table);
  ASSERT_GT(buckets, 0u);

  lambda = (double)n / (double)buckets;

  printf("init %u keys, buckets: %u, λ = (keys/buckets) = %.3f, cost %llu us\n", (uint32_t)n,
         (uint32_t)buckets, lambda, end - start);

  keys = TKMEM_ZALLOCN(size_t, n);
  ASSERT_TRUE(keys != NULL);

  /* 使用随机种子并打印，便于复现；gen_keys 和 gen_miss_keys 共用同一序列。 */
  printf("random seed: %u\n", seed);
  srand(seed);
  raw_hash_table_test_gen_keys(keys, n);

  /* 设置全部键，测量耗时。 */
  start = time_now_us();
  raw_hash_table_test_add_keys(&table, keys, n);
  end = time_now_us();
  printf("add %u keys, cost %llu us, avg %.1f ns/add\n", (uint32_t)n, end - start,
         (double)(end - start) * 1000.0 / (double)n);

  /* 获取全部键(并核对值)，测量耗时。 */
  start = time_now_us();
  raw_hash_table_test_get_keys(&table, keys, n);
  end = time_now_us();
  printf("get %u keys, cost %llu us, avg %.1f ns/get\n", (uint32_t)n, end - start,
         (double)(end - start) * 1000.0 / (double)n);

  /* 实测命中查找的平均比较次数：定位到桶之后，线性扫描几个元素才命中。 */
  comparisons = raw_hash_table_test_count_hit_probes(&table, keys, n, &hit_sq_sum);
  probes_per_hit = (double)comparisons / (double)n;
  probes_tolerance = raw_hash_table_test_probes_tolerance(comparisons, hit_sq_sum, n);
  /* 理论值：分离链表在均匀哈希下，命中查找平均比较1+负载/2次。 */
  printf("average probes per hit: %.3f (theory: 1 + λ/2 = %.3f)\n", probes_per_hit,
         1.0 + lambda / 2.0);
  ASSERT_NEAR(probes_per_hit, 1.0 + lambda / 2.0, probes_tolerance);

  /* miss路径：生成确认不在表中的键(发现碰撞就重新生成)，验证未命中语义并测量耗时。 */
  miss_keys = TKMEM_ZALLOCN(size_t, n);
  ASSERT_TRUE(miss_keys != NULL);
  raw_hash_table_test_gen_miss_keys(&table, miss_keys, n);

  start = time_now_us();
  raw_hash_table_test_get_miss_keys(&table, miss_keys, n);
  end = time_now_us();
  printf("get %u miss keys, cost %llu us, avg %.1f ns/miss\n", (uint32_t)n, end - start,
         (double)(end - start) * 1000.0 / (double)n);

  /* 未命中查找必须扫完整个桶，平均比较次数 = 平均桶长 = 负载因子。 */
  miss_comparisons = raw_hash_table_test_count_miss_probes(&table, miss_keys, n, &miss_sq_sum);
  probes_per_miss = (double)miss_comparisons / (double)n;
  probes_tolerance = raw_hash_table_test_probes_tolerance(miss_comparisons, miss_sq_sum, n);
  printf("average probes per miss: %.3f (theory: λ = %.3f)\n", probes_per_miss, lambda);
  ASSERT_NEAR(probes_per_miss, lambda, probes_tolerance);

  /* 统计并打印桶内元素个数的分布，同时校验接近Poisson(λ)。 */
  raw_hash_table_test_build_histogram(&table, buckets, histogram, &total, &max_chain);
  ASSERT_EQ(total, table.size);

  raw_hash_table_test_print_histogram(histogram, n, buckets);

  /* 按负载因子λ算出泊松分布下的最大链长上界，链长不应超过它。 */
  ASSERT_LE(max_chain, raw_hash_table_test_max_chain_bound(lambda, buckets));

  TKMEM_FREE(keys);
  TKMEM_FREE(miss_keys);

  start = time_now_us();
  ASSERT_EQ(tk_raw_hash_table_deinit(&table), RET_OK);
  end = time_now_us();
  printf("deinit, cost %llu us\n", end - start);
}
