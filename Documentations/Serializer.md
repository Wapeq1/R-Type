# MessageSerializer Documentation

The `MessageSerializer` class is responsible for serializing and deserializing network messages, ensuring data integrity with CRC32 and optimizing bandwidth with RLE compression.

## Packet Structure

The serialized packet format is as follows:

| Field | Size | Description |
|---|---|---|
| **Length** | 4 bytes | The length of the payload. The Most Significant Bit (MSB) indicates if the payload is compressed (1 = compressed, 0 = raw). |
| **Payload** | Variable | The actual message data (compressed or raw). |
| **CRC32** | 4 bytes | A CRC32 checksum of the entire packet (Length + Payload) to ensure integrity. |

## Methods

### `serialize`

```cpp
std::vector<uint8_t> serialize(const Message &msg);
```

- **Input**: A `Message` object containing the payload.
- **Output**: A `std::vector<uint8_t>` containing the serialized packet.
- **Process**:
    1. Attempts to compress the payload using RLE.
    2. If compression reduces size, uses the compressed payload and sets the compression flag.
    3. Constructs the packet: `[Length (with flag)] + [Payload]`.
    4. Calculates CRC32 of the packet so far.
    5. Appends CRC32 to the end.

### `deserialize`

```cpp
bool deserialize(const std::vector<uint8_t> &buffer, Message &msg);
```

- **Input**: A raw byte buffer and a target `Message` object.
- **Output**: `true` if successful, `false` otherwise.
- **Process**:
    1. Checks if buffer size is sufficient (min 8 bytes).
    2. Extracts length and compression flag.
    3. Validates buffer size against extracted length.
    4. Extracts payload and CRC.
    5. Verifies CRC32.
    6. Decompresses payload if the compression flag was set.
    7. Updates the `Message` object.

### `calculateCrc32`

```cpp
uint32_t calculateCrc32(const uint8_t *data, size_t len);
```

- Computes the CRC32 checksum of the given data.

## Compression Algorithm

The serializer uses a Run-Length Encoding (RLE) variant similar to **PackBits**:

- **Run**: A sequence of identical bytes. Encoded as `[257 - count] [byte]`.
- **Literal**: A sequence of non-identical bytes. Encoded as `[count - 1] [bytes...]`.

This simple compression is effective for payloads with repeated data.
