#include "../src/Tools/Network/NetworkStruct.hpp"
#include "../src/Tools/Network/Serializer/Serializer.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include <vector>

void test_high_redundancy() {
  MessageSerializer serializer;
  Message msg;
  msg.length = 100;
  msg.payload.assign(100, 'A'); // 100 'A's
  msg.crc = 0;                  // Will be calculated

  std::vector<uint8_t> serialized = serializer.serialize(msg);

  // Original size: 4 (len) + 100 (payload) + 4 (crc) = 108
  // Compressed: 4 (len) + 2 (RLE: 1 byte header, 1 byte val) + 4 (crc) = 10
  // Wait, PackBits for 100 'A's:
  // 100 'A's -> Run of 100. Header = 257 - 100 = 157 (0x9D). Followed by 'A'.
  // So payload is 2 bytes.
  // Total
  //
  // Total size should be 4 + 2 + 4 = 10 bytes.

  std::cout << "High Redundancy: Original payload 100 bytes -> Serialized "
            << serialized.size() << " bytes" << std::endl;

  assert(serialized.size() < 108);
  assert(serialized.size() == 10);

  Message deserialized;
  bool success = serializer.deserialize(serialized, deserialized);
  assert(success);
  assert(deserialized.payload.size() == 100);
  for (size_t i = 0; i < 100; ++i) {
    assert(deserialized.payload[i] == 'A');
  }
  std::cout << "  -> PASS" << std::endl;
}

void test_low_redundancy() {
  MessageSerializer serializer;
  Message msg;
  msg.length = 100;
  for (int i = 0; i < 100; ++i) {
    msg.payload.push_back(i % 256);
  }
  msg.crc = 0;

  std::vector<uint8_t> serialized = serializer.serialize(msg);

  // Should not compress or compressed size >= original, so it falls back to
  // raw. Raw size: 108 bytes.

  std::cout << "Low Redundancy: Original payload 100 bytes -> Serialized "
            << serialized.size() << " bytes" << std::endl;

  // It might be slightly larger if it tried to compress and failed, but my
  // logic falls back to raw if compressed >= original. So it should be exactly
  // 108.
  assert(serialized.size() == 108);

  Message deserialized;
  bool success = serializer.deserialize(serialized, deserialized);
  assert(success);
  assert(deserialized.payload.size() == 100);
  for (int i = 0; i < 100; ++i) {
    assert(deserialized.payload[i] == (i % 256));
  }
  std::cout << "  -> PASS" << std::endl;
}

void test_empty_payload() {
  MessageSerializer serializer;
  Message msg;
  msg.length = 0;
  msg.crc = 0;

  std::vector<uint8_t> serialized = serializer.serialize(msg);
  // 4 (len) + 0 + 4 (crc) = 8 bytes.

  std::cout << "Empty Payload: Serialized " << serialized.size() << " bytes"
            << std::endl;
  assert(serialized.size() == 8);

  Message deserialized;
  bool success = serializer.deserialize(serialized, deserialized);
  assert(success);
  assert(deserialized.payload.empty());
  std::cout << "  -> PASS" << std::endl;
}

void test_mixed_data() {
  MessageSerializer serializer;
  Message msg;
  // 10 'A's, 10 'B's, 0-9, 10 'C's
  for (int i = 0; i < 10; ++i)
    msg.payload.push_back('A');
  for (int i = 0; i < 10; ++i)
    msg.payload.push_back('B');
  for (int i = 0; i < 10; ++i)
    msg.payload.push_back(i);
  for (int i = 0; i < 10; ++i)
    msg.payload.push_back('C');

  msg.length = msg.payload.size(); // 40 bytes

  std::vector<uint8_t> serialized = serializer.serialize(msg);

  // 10 'A's -> 2 bytes
  // 10 'B's -> 2 bytes
  // 0-9 -> 1 byte header + 10 bytes data = 11 bytes
  // 10 'C's -> 2 bytes
  // Payload total: 17 bytes.
  // Total: 4 + 17 + 4 = 25 bytes.

  std::cout << "Mixed Data: Original 40 bytes -> Serialized "
            << serialized.size() << " bytes" << std::endl;

  assert(serialized.size() < 40 + 8);
  // Exact size check might depend on implementation details of run detection,
  // but should be around 25.

  Message deserialized;
  bool success = serializer.deserialize(serialized, deserialized);
  assert(success);
  assert(deserialized.payload.size() == 40);
  for (int i = 0; i < 10; ++i)
    assert(deserialized.payload[i] == 'A');
  for (int i = 0; i < 10; ++i)
    assert(deserialized.payload[10 + i] == 'B');
  for (int i = 0; i < 10; ++i)
    assert(deserialized.payload[20 + i] == i);
  for (int i = 0; i < 10; ++i)
    assert(deserialized.payload[30 + i] == 'C');

  std::cout << "  -> PASS" << std::endl;
}

int main() {
  test_high_redundancy();
  test_low_redundancy();
  test_empty_payload();
  test_mixed_data();
  std::cout << "All tests passed!" << std::endl;
  return 0;
}
