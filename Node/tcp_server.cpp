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
  addr.sin_addr.s_addr = INADDR_ANY;
  if (bind(fd, (sockaddr*)&addr, sizeof(addr)) < 0) {
    perror("bind");
    close(fd);
    return 1;
  }

  std::cout << "Server bound to port 5000" << std::endl;

  if (listen(fd, 5) < 0) {
    perror("listen");
    close(fd);
    return 1;
  }

  std::cout << "Server is listening..." << std::endl;

  sockaddr_in client_addr{};
  socklen_t client_len = sizeof(client_addr);

  int client_fd = accept(fd, (sockaddr*)&client_addr, &client_len);
  if (client_fd < 0) {
    perror("accept");
    close(fd);
    return 1;
  }

  std::cout << "Client connected!" << std::endl;

  char buffer[1024]{};
  int bytes_received = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
  if (bytes_received > 0) {
    std::cout << "Received: " << buffer << std::endl;
    std::cout << "Bytes: " << bytes_received << std::endl;
  }

  close(client_fd);
  close(fd);

  return 0;
}