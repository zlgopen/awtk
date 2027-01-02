#include "tkc/socket_helper.h"
#include "tkc/utils.h"
#include "gtest/gtest.h"

#ifdef WITH_SOCKET
#ifndef WIN32
#include <fcntl.h>
#include <unistd.h>

static int socket_helper_count_open_fds(void) {
  int i = 0;
  int count = 0;

  for (i = 0; i < 1024; i++) {
    if (fcntl(i, F_GETFD) != -1) {
      count++;
    }
  }

  return count;
}
#endif /*WIN32*/

TEST(socket_helper, tcp_listen_and_udp_listen) {
  int tcp_sock = -1;
  int udp_sock = -1;

  ASSERT_EQ(tk_socket_init(), RET_OK);
  tcp_sock = tk_tcp_listen(0);
  ASSERT_GE(tcp_sock, 0);
  ASSERT_EQ(tk_socket_close(tcp_sock), RET_OK);

  udp_sock = tk_udp_listen(0);
  ASSERT_GE(udp_sock, 0);
  ASSERT_EQ(tk_socket_close(udp_sock), RET_OK);
}

TEST(socket_helper, listen_bind_fail_does_not_leak) {
  int i = 0;
  int tcp_sock = -1;
  int tcp_port = -1;
#ifndef WIN32
  int fds_before = 0;
  int fds_after = 0;
#endif /*WIN32*/

  ASSERT_EQ(tk_socket_init(), RET_OK);
  tcp_sock = tk_tcp_listen(0);
  ASSERT_GE(tcp_sock, 0);
  tcp_port = tk_socket_get_port(tcp_sock);
  ASSERT_GT(tcp_port, 0);

#ifndef WIN32
  fds_before = socket_helper_count_open_fds();
#endif /*WIN32*/
  for (i = 0; i < 64; i++) {
#ifdef WIN32
    /* Windows 的 SO_REUSEADDR 允许再次绑定已占用端口，改用无法解析的地址触发失败路径 */
    ASSERT_EQ(tk_tcp_listen_ex("not-an-ip-awtk-bind-test", tcp_port), -1);
#else
    ASSERT_EQ(tk_tcp_listen(tcp_port), -1);
#endif /*WIN32*/
  }
#ifndef WIN32
  fds_after = socket_helper_count_open_fds();
  ASSERT_EQ(fds_after, fds_before);
#endif /*WIN32*/

  ASSERT_EQ(tk_socket_close(tcp_sock), RET_OK);
}

TEST(socket_helper, bind_ex_invalid_ip) {
  int sock = -1;

  ASSERT_EQ(tk_socket_init(), RET_OK);
  sock = (int)socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  ASSERT_GE(sock, 0);
  ASSERT_EQ(tk_socket_bind_ex(sock, "not-an-ip-awtk-bind-test", 0), RET_FAIL);
  ASSERT_EQ(tk_socket_close(sock), RET_OK);
}
#endif /*WITH_SOCKET*/

#if 0
TEST(socket_helper, get_ip_by_ifname) {
  darray_t ips;
  darray_init(&ips, 10, default_destroy, NULL);
  ret_t ret = tk_socket_get_ips_by_ifname(L"以太网 3", &ips);
  ASSERT_EQ(ret, RET_OK);
  ASSERT_EQ(ips.size, 4);
  for (size_t i = 0; i < ips.size; i++) {
    printf("%s \r\n", (char*)darray_get(&ips, i));
  }
  darray_deinit(&ips);
}
#endif
