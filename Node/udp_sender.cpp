#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstring>
#include <iostream>

int main() {
  int fd = socket(AF_INET, SOCK_DGRAM, 0);
  if (fd < 0) {
    perror("socket");
    return 1;
  }

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(5000);
  inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

  const char* message = "Hello from WSL!";

  int bytes_sent =
      sendto(fd, message, strlen(message), 0, (sockaddr*)&addr, sizeof(addr));

  if (bytes_sent < 0) {
    perror("sendto");
    close(fd);
    return 1;
  }

  std::cout << "Sent bytes: " << bytes_sent << std::endl;

  close(fd);

  return 0;
}