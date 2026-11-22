#include "acars_modulator.h"

// Функция генерации одного бита (MSK / AFSK модуляция)
std::vector<double> generateBit(bool bit, double& currentPhase,
                                const AcarsConfig& cfg) {
  int samplesPerBit = static_cast<int>(cfg.sampleRate / cfg.baudRate);
  std::vector<double> signal(samplesPerBit);

  // Выбираем частоту в зависимости от бита
  double freq = bit ? cfg.freqMark : cfg.freqSpace;
  double phaseStep = 2.0 * M_PI * freq / cfg.sampleRate;

  for (int i = 0; i < samplesPerBit; ++i) {
    signal[i] = std::sin(currentPhase);
    currentPhase += phaseStep;

    // Ограничиваем фазу для точности
    if (currentPhase > 2.0 * M_PI) {
      currentPhase -= 2.0 * M_PI;
    }
  }
  return signal;
}

std::vector<bool> encode_char_to_bits(std::string word) {
  std::vector<bool> result = {};
  if (word.empty()) {
    std::cout << "The std::string word is empty" << std::endl;
    return result;
  }

  result.reserve(word.size() * 8);

  for (size_t i = 0; i < word.size(); i++) {
    size_t count = 0;
    unsigned char char_bits = static_cast<unsigned char>(word[i]);
    for (int j = 0; j < 7; j++) {
      bool temp = (char_bits >> j) & 1;
      result.push_back(temp);
      if (temp) {
        count++;
      }
    }

    // 8-м элементом добавляем бит четности
    result.push_back(count % 2 == 0);
  }
  return result;
}

// Генерация целого пакета ACARS из вектора бит
std::vector<double> generateAcarsPacket(const std::vector<bool>& bits,
                                        const AcarsConfig& cfg) {
  std::vector<double> packet;
  double phase = 0.0;

  // В ACARS перед данными всегда идет преамбула (чередование 1 и 0 для
  // синхронизации)
  std::vector<bool> preamble = {1, 1, 0, 1, 0, 1, 0, 0,   //    [  +  ]
                                0, 1, 0, 1, 0, 1, 0, 1,   //    [  *  ]
                                0, 1, 1, 0, 1, 0, 0, 0,   //    [ SYN ]
                                0, 1, 1, 0, 1, 0, 0, 0,   //    [ SYN ]
                                1, 0, 0, 0, 0, 0, 0, 0};  //    [ SOH ]

  for (bool bit : preamble) {
    auto bitSignal = generateBit(bit, phase, cfg);
    packet.insert(packet.end(), bitSignal.begin(), bitSignal.end());
  }

  // Сами полезные данные
  for (bool bit : bits) {
    auto bitSignal = generateBit(bit, phase, cfg);
    packet.insert(packet.end(), bitSignal.begin(), bitSignal.end());
  }

  return packet;
}

/* int main(void) {
  double fase = 0.0;
  int bit1 = 1;
  int bit2 = 0;
  AcarsConfig cfg;
  std::vector<double> vector = generateBit(bit2, fase, cfg);

  for (auto n : vector) {
    std::cout << n << std::endl;
  }

  return 0;
} */
