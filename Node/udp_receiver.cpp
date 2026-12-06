#include "include/packet.h"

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

  sockaddr_in sender{};
  socklen_t sender_len = sizeof(sender);

  std::vector<uint32_t> rcv_sequence;
  std::unordered_set<uint32_t> u_set_numbers;

  for (size_t i = 0; i < 7; i++) {
    Packet packet{};
    sender_len = sizeof(sender);

    int bytes_received = recvfrom(fd, &packet, sizeof(packet), MSG_TRUNC,
                                  (sockaddr*)&sender, &sender_len);

    std::cout << "Received bytes: " << bytes_received << std::endl;
    std::cout << "Expected bytes: " << sizeof(packet) << std::endl;

    if (bytes_received == -1) {
      perror("recvfrom");
      break;
    }

    if (bytes_received != sizeof(packet)) {
      std::cout << "Invalid packet size!" << std::endl;
      continue;
    }

    uint32_t sequence = ntohl(packet.sequence);
    rcv_sequence.push_back(sequence);
    std::cout << "received packet " << sequence << std::endl;

    if (!u_set_numbers.insert(sequence).second) {
      std::cout << "Duplicate found: " << sequence << std::endl;
    }
  }

  close(fd);

  return 0;
}