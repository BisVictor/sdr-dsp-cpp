#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <iostream>

int main() {
  int fd = socket(AF_INET, SOCK_DGRAM, 0);
  if (fd < 0) {
    perror("socket");
    return 1;
  }

  std::cout << "Socket fd: " << fd << std::endl;
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(5000);
  addr.sin_addr.s_addr = INADDR_ANY;

  if (bind(fd, (sockaddr*)&addr, sizeof(addr)) < 0) {
    perror("bind");
    close(fd);
    return 1;
  }

  std::cout << "Socket bound to port 5000" << std::endl;

  char buffer[1024];
  sockaddr_in sender{};
  socklen_t sender_len = sizeof(sender);

  int bytes_received =
      recvfrom(fd, buffer, sizeof(buffer), 0, (sockaddr*)&sender, &sender_len);

  if (bytes_received == -1) {
    perror("recvfrom");
    close(fd);
    return 1;
  }

  std::cout << "Received bytes: " << bytes_received << std::endl;
  std::cout << "Message: " << std::string(buffer, bytes_received) << std::endl;

  close(fd);

  return 0;
}