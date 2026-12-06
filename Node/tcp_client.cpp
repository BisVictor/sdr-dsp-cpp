
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstring>
#include <iostream>

int main() {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) {
    perror("socket");
    return 1;
  }

  std::cout << "TCP socket created: " << fd << std::endl;

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(5000);
  inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

  if (connect(fd, (sockaddr*)&addr, sizeof(addr)) < 0) {
    perror("connect");
    close(fd);
    return 1;
  }

  std::cout << "Connected to server!" << std::endl;

  // 4. Отправляем сообщение
  const char* message = "Hello from TCP client!";

  int bytes_sent = send(fd, message, strlen(message), 0);

  if (bytes_sent < 0) {
    perror("send");
  } else {
    std::cout << "Sent bytes: " << bytes_sent << std::endl;
  }

  close(fd);

  return 0;
}