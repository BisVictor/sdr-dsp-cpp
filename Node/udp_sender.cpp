#include "include/packet.h"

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

  std::vector<int> seq = {1, 2, 3, 5, 6, 6, 6};

  for (auto i : seq) {
    Packet packet{};
    packet.sequence = htonl(i);

    std::snprintf(packet.payload, sizeof(packet.payload), "Packet #%u", i);

    int bytes_sent =
        sendto(fd, &packet, 100, 0, (sockaddr*)&addr, sizeof(addr));
    if (bytes_sent == -1) {
      perror("sendto");
      break;
    }
  }
  std::cout << "Sending completed." << std::endl;

  close(fd);

  return 0;
}