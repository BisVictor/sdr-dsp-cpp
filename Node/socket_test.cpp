#include <sys/socket.h>
#include <unistd.h>

#include <iostream>

int main() {
  int udp_fd = socket(AF_INET, SOCK_DGRAM, 0);
  int tcp_fd = socket(AF_INET, SOCK_STREAM, 0);

  std::cout << "UDP fd: " << udp_fd << std::endl;
  std::cout << "TCP fd: " << tcp_fd << std::endl;

  close(udp_fd);
  close(tcp_fd);

  std::cout << "Socket closed." << std::endl;

  return 0;
}