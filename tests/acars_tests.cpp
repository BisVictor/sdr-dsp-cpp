#include <gtest/gtest.h>

#include "SDR_prog.h"
#include "acars_modulator.h"
#include "filter.h"

// g++ -I. tests/acars_tests.cpp SDR_prog.cpp acars_modulator.cpp -o run_tests
// -lgtest -lgtest_main -lpthread -lsndfile

// --- ТЕСТЫ ---

TEST(Acars_Test, Test1_GenerateBitLengthAndPhase) {
  AcarsConfig cfg;
  cfg.sampleRate = 48000.0;
  cfg.baudRate = 2400.0;

  // Вычисляем, сколько семплов должно быть в одном бите: 48000 / 2400 = 20
  // семплов
  size_t expected_samples = static_cast<size_t>(cfg.sampleRate / cfg.baudRate);

  double currentPhase = 0.0;
  bool test_bit = true;

  std::vector<double> signal = generateBit(test_bit, currentPhase, cfg);

  // размер вектора совпадает с расчетным?
  ASSERT_EQ(signal.size(), expected_samples);

  // фаза изменилась и не осталась нулевой?
  EXPECT_NE(currentPhase, 0.0);

  // Проверяем частоту тона
  double phase_step = 2.0 * M_PI * cfg.freqMark / cfg.sampleRate;

  for (size_t i = 1; i < signal.size(); ++i) {
    double expected = std::sin(i * phase_step);

    EXPECT_NEAR(signal[i], expected, 1e-6);
  }
}

TEST(Acars_Test, Test2_GenerateAcarsPacket) {
  AcarsConfig cfg;
  std::vector<bool> bits = {1, 1, 1, 0, 0, 0, 1, 1, 1};
  std::vector<double> test_vector = generateAcarsPacket(bits, cfg);
  saveSignal(test_vector, "tests/signal_data/test2.csv");
  ASSERT_GT(test_vector.size(), 200);
}

TEST(Acars_Test, Test3_downsample_signal) {
  AcarsConfig cfg;
  // cfg.sampleRate = 1024000;
  std::vector<bool> bits = {1, 1, 1, 0, 0, 0, 1, 1, 1};
  std::vector<double> test_vector = generateAcarsPacket(bits, cfg);
  saveSignal(test_vector, "tests/signal_data/test3_before.csv");

  std::vector<std::complex<float>> iq_signal;
  iq_signal.reserve(test_vector.size());
  for (double sample : test_vector) {
    iq_signal.emplace_back(static_cast<float>(sample), 0.0f);
  }
  std::vector<std::complex<float>> result = downsample_signal(iq_signal, 5);
  saveSignal(result, "tests/signal_data/test3_after.csv");
  // std::cout << iq_signal.size() << result.size();
  ASSERT_EQ(result.size(), (iq_signal.size() / 5));
}

TEST(Acars_Test, Test4_design_lowpass_fir) {
  AcarsConfig cfg;
  std::vector<float> test_vector;
  test_vector.reserve(101);
  float sample_rate = static_cast<float>(cfg.sampleRate);
  test_vector = design_lowpass_fir(101, sample_rate, 1200.0f);
  saveSignal(test_vector, "tests/signal_data/test4.csv");
  ASSERT_EQ(test_vector.size(), 101);
  EXPECT_NEAR(std::accumulate(test_vector.begin(), test_vector.end(), 0.0f),
              1.0f, 0.001f);
}

TEST(Acars_Test, Test5_lowpass_fir) {
  AcarsConfig cfg;
  std::vector<float> test_vector;
  test_vector.reserve(101);
  float sample_rate = static_cast<float>(cfg.sampleRate);
  test_vector = design_lowpass_fir(101, sample_rate, 1200.0f);

  std::vector<bool> bits = {1, 1, 1, 0, 0, 0, 1, 1, 1};
  std::vector<double> modulation = generateAcarsPacket(bits, cfg);
  std::vector<std::complex<float>> iq_signal;
  iq_signal.reserve(modulation.size());
  for (double sample : modulation) {
    iq_signal.emplace_back(static_cast<float>(sample), 0.0f);
  }
  saveSignal(iq_signal, "tests/signal_data/test5_before.csv");

  std::vector<std::complex<float>> vector_after_filtration;
  vector_after_filtration.reserve(iq_signal.size());
  FirFilter filter(test_vector);

  for (auto sample : iq_signal) {
    std::complex<float> temp = filter.process_sample(sample);
    vector_after_filtration.push_back(temp);
  }
  saveSignal(vector_after_filtration, "tests/signal_data/test5_after.csv");
  ASSERT_EQ(iq_signal.size(), vector_after_filtration.size());
}

TEST(Acars_Test, Test6_design_bandpass_fir) {
  AcarsConfig cfg;
  std::vector<float> coeffs_1200 =
      design_bandpass_fir(101, cfg.sampleRate, 1000.0f, 1400.0f);
  saveSignal(coeffs_1200, "tests/signal_data/test6.csv");
  ASSERT_EQ(coeffs_1200.size(), 101);
}

TEST(Acars_Test, Test7_bandpass_fir) {
  AcarsConfig cfg;
  cfg.sampleRate = 32000;
  std::vector<float> coeffs_1200 =
      design_bandpass_fir(17, cfg.sampleRate, 1000.0f, 1400.0f);

  std::vector<bool> bits = {1, 1, 1, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 1, 1, 1, 0,
                            0, 0, 1, 1, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
                            0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0,
                            1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1};

  std::vector<double> modulation = generateAcarsPacket(bits, cfg);
  std::vector<std::complex<float>> iq_signal;
  iq_signal.reserve(modulation.size());
  for (double sample : modulation) {
    iq_signal.emplace_back(static_cast<float>(sample), 0.0f);
  }
  saveSignal(iq_signal, "tests/signal_data/test7_before.csv");

  std::vector<std::complex<float>> vector_after_filtration;
  vector_after_filtration.reserve(iq_signal.size());
  FirFilter filter(coeffs_1200);

  for (auto sample : iq_signal) {
    std::complex<float> temp = filter.process_sample(sample);
    vector_after_filtration.push_back(temp);
  }
  saveSignal(vector_after_filtration, "tests/signal_data/test7_after.csv");
  ASSERT_EQ(iq_signal.size(), vector_after_filtration.size());
}

TEST(Acars_Test, Test8_bandpass_fir) {
  AcarsConfig cfg;
  cfg.sampleRate = 32000;
  std::vector<float> coeffs_2400 =
      design_bandpass_fir(51, cfg.sampleRate, 2200.0f, 2600.0f);

  std::vector<bool> bits = {1, 1, 1, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 1, 1, 1, 0,
                            0, 0, 1, 1, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
                            0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0,
                            1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1};

  std::vector<double> modulation = generateAcarsPacket(bits, cfg);
  std::vector<std::complex<float>> iq_signal;
  iq_signal.reserve(modulation.size());
  for (double sample : modulation) {
    iq_signal.emplace_back(static_cast<float>(sample), 0.0f);
  }
  saveSignal(iq_signal, "tests/signal_data/test8_before.csv");

  std::vector<std::complex<float>> vector_after_filtration;
  vector_after_filtration.reserve(iq_signal.size());
  FirFilter filter(coeffs_2400);

  for (auto sample : iq_signal) {
    std::complex<float> temp = filter.process_sample(sample);
    vector_after_filtration.push_back(temp);
  }
  saveSignal(vector_after_filtration, "tests/signal_data/test8_after.csv");
  ASSERT_EQ(iq_signal.size(), vector_after_filtration.size());
}

TEST(Acars_Test, Test9_modulation_and_extract_raw_bits) {
  AcarsConfig cfg;
  cfg.sampleRate = 32000;

  std::vector<bool> bits =  //{1};
      {
          0, 0, 0, 1, 0, 1, 1, 0,  // h
          1, 0, 1, 0, 0, 1, 1, 1,  // e
  };

  std::vector<double> modulation = generateAcarsPacket(bits, cfg);
  std::vector<std::complex<float>> iq_signal;
  iq_signal.reserve(modulation.size());
  for (double sample : modulation) {
    iq_signal.emplace_back(static_cast<float>(sample),
                           static_cast<float>(sample));
  }
  saveSignal(iq_signal, "tests/signal_data/test9_before.csv");

  std::vector<float> coeffs_1200 =
      design_bandpass_fir(31, cfg.sampleRate, 1000.0f, 1400.0f);
  saveSignal(coeffs_1200, "tests/signal_data/test9_coeffs_1200.csv");

  std::vector<float> coeffs_2400 =
      design_bandpass_fir(31, cfg.sampleRate, 2200.0f, 2600.0f);
  saveSignal(coeffs_2400, "tests/signal_data/test9_coeffs_2400.csv");

  // фильтрация 1
  std::vector<std::complex<float>> vector_1200;
  vector_1200.reserve(iq_signal.size());
  FirFilter filter(coeffs_1200);

  for (auto sample : iq_signal) {
    std::complex<float> temp = filter.process_sample(sample);
    vector_1200.push_back(temp);
  }

  // фильтрация 2
  std::vector<std::complex<float>> vector_2400;
  vector_2400.reserve(iq_signal.size());
  FirFilter filter2(coeffs_2400);

  for (auto sample : iq_signal) {
    std::complex<float> temp = filter2.process_sample(sample);
    vector_2400.push_back(temp);
  }

  // сохраняем сигнал после фильтрации
  // saveSignal(vector_1200, "tests/signal_data/test9_after_fir1.csv");
  // saveSignal(vector_2400, "tests/signal_data/test9_after_fir2.csv");

  std::vector<uint8_t> raw_bits;
  raw_bits.reserve(iq_signal.size());
  raw_bits =
      extract_raw_bits(iq_signal.size(), vector_1200, vector_2400, 0.0245);

  // for (auto temp : raw_bits) std::cout << (temp ? 1 : 0) << " ";

  AcarsParser parser(cfg);
  std::vector<uint8_t> demodulate_bits = parser.parse_bitstream(raw_bits);

  std::vector<bool> bits2 = {
      0, 1, 0, 1, 0, 0, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 1, 0, 1, 0,
      0, 0, 0, 1, 1, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1,
      1, 0, 1, 0, 0, 0, 0, 1, 1, 0, 0, 1, 0, 1, 0, 1, 1, 0, 1, 1,
      0, 0, 0, 1, 1, 0, 1, 1, 0, 0, 0, 1, 1, 0, 1, 1, 1, 1,  // hello
  };

  // std::cout << std::endl << "вывод2: " << std::endl;
  // for (auto bit : bits2) std::cout << (bit ? 1 : 0) << " ";

  std::vector<uint8_t> reference_bits = {
      0, 1, 0, 1, 0, 0,        // +
      0, 1, 0, 1, 0, 1, 0, 1,  // *
      0, 1, 1, 0, 1, 0, 0, 0,  // SYN
      0, 1, 1, 0, 1, 0, 0, 0,  // SYN
      1, 0, 0, 0, 0, 0, 0, 0,  // SOH
      0, 0, 0, 1, 0, 1, 1, 0,  // h
      1, 0, 1, 0, 0, 1, 1, 1,  // e
      0, 0, 1, 1, 0, 1, 1, 1,  // l
      0, 0, 1, 1, 0, 1, 1, 1,  // l
      1, 1, 1, 1, 0, 1, 1, 1   // o

  };

  for (size_t i = 0; i < 70; i++) {
    ASSERT_EQ(reference_bits[i], demodulate_bits[i]);
  }
}

TEST(Acars_Test, Test10_encode_char_to_bits) {
  std::vector<bool> bits;

  bits = encode_char_to_bits("he");
  std::vector<bool> reference_bits = {0, 0, 0, 1, 0, 1, 1, 0,   // h
                                      1, 0, 1, 0, 0, 1, 1, 1};  // e
  for (size_t i = 0; i < bits.size(); i++) {
    // std::cout << (bits[i] ? 1 : 0);
    ASSERT_EQ(reference_bits[i], bits[i]);
  }
}

TEST(Acars_Test, Test11_modulation_and_extract_raw_bits) {
  AcarsConfig cfg;
  cfg.sampleRate = 32000;

  std::vector<bool> bits = encode_char_to_bits("hello");
  std::vector<double> modulation = generateAcarsPacket(bits, cfg);

  std::vector<std::complex<float>> iq_signal;
  iq_signal.reserve(modulation.size());
  for (double sample : modulation) {
    iq_signal.emplace_back(static_cast<float>(sample),
                           static_cast<float>(sample));
  }
  saveSignal(iq_signal, "tests/signal_data/test11_before.csv");

  std::vector<float> coeffs_1200 =
      design_bandpass_fir(31, cfg.sampleRate, 1000.0f, 1400.0f);
  saveSignal(coeffs_1200, "tests/signal_data/test11_coeffs_1200.csv");

  std::vector<float> coeffs_2400 =
      design_bandpass_fir(31, cfg.sampleRate, 2200.0f, 2600.0f);
  saveSignal(coeffs_2400, "tests/signal_data/test11_coeffs_2400.csv");

  // фильтрация 1
  std::vector<std::complex<float>> vector_1200;
  vector_1200.reserve(iq_signal.size());
  FirFilter filter(coeffs_1200);

  for (auto sample : iq_signal) {
    std::complex<float> temp = filter.process_sample(sample);
    vector_1200.push_back(temp);
  }

  // фильтрация 2
  std::vector<std::complex<float>> vector_2400;
  vector_2400.reserve(iq_signal.size());
  FirFilter filter2(coeffs_2400);

  for (auto sample : iq_signal) {
    std::complex<float> temp = filter2.process_sample(sample);
    vector_2400.push_back(temp);
  }

  // сохраняем сигнал после фильтрации
  // saveSignal(vector_1200, "tests/signal_data/test9_after_fir1.csv");
  // saveSignal(vector_2400, "tests/signal_data/test9_after_fir2.csv");

  std::vector<uint8_t> raw_bits;
  raw_bits.reserve(iq_signal.size());
  raw_bits =
      extract_raw_bits(iq_signal.size(), vector_1200, vector_2400, 0.0245);

  // for (auto temp : raw_bits) std::cout << (temp ? 1 : 0) << " ";

  AcarsParser parser(cfg);
  std::vector<uint8_t> demodulate_bits = parser.parse_bitstream(raw_bits);

  std::vector<uint8_t> reference_bits = {
      0, 1, 0, 1, 0, 0,        // +
      0, 1, 0, 1, 0, 1, 0, 1,  // *
      0, 1, 1, 0, 1, 0, 0, 0,  // SYN
      0, 1, 1, 0, 1, 0, 0, 0,  // SYN
      1, 0, 0, 0, 0, 0, 0, 0,  // SOH
      0, 0, 0, 1, 0, 1, 1, 0,  // h
      1, 0, 1, 0, 0, 1, 1, 1,  // e
      0, 0, 1, 1, 0, 1, 1, 1,  // l
      0, 0, 1, 1, 0, 1, 1, 1,  // l
      1, 1, 1, 1, 0, 1, 1, 1   // o

  };

  for (size_t i = 37; i < 70; i++) {
    std::cout << "ref: " << (reference_bits[i] ? 1 : 0)
              << " bits: " << (demodulate_bits[i] ? 1 : 0)
              << (reference_bits[i] == demodulate_bits[i] ? " +" : " -")
              << std::endl;
  }
}