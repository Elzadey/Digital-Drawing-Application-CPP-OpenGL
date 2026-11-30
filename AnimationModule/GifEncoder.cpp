#include "GifEncoder.h"

#include <map>
#include <vector>

namespace animation {

namespace {
    void writeWord(std::ostream& output, unsigned int value) {
        output.put(static_cast<char>(value & 0xff));
        output.put(static_cast<char>((value >> 8) & 0xff));
    }

    void writeSubBlocks(std::ostream& output, const std::vector<unsigned char>& bytes) {
        std::size_t offset = 0;
        while (offset < bytes.size()) {
            const std::size_t count = (bytes.size() - offset > 255)
                ? 255
                : bytes.size() - offset;
            output.put(static_cast<char>(count));
            output.write(reinterpret_cast<const char*>(bytes.data() + offset),
                         static_cast<std::streamsize>(count));
            offset += count;
        }
        output.put(0);
    }

    std::vector<unsigned char> quantize(const std::vector<unsigned char>& rgb,
                                        int width,
                                        int height) {
        const std::size_t pixelCount = static_cast<std::size_t>(width) * height;
        std::vector<unsigned char> indexed(pixelCount);
        for (std::size_t i = 0; i < pixelCount; ++i) {
            const unsigned char red = rgb[i * 3];
            const unsigned char green = rgb[i * 3 + 1];
            const unsigned char blue = rgb[i * 3 + 2];
            indexed[i] = static_cast<unsigned char>(
                ((red >> 5) << 5) | ((green >> 5) << 2) | (blue >> 6));
        }
        return indexed;
    }

    std::vector<unsigned char> encodeLzw(const std::vector<unsigned char>& pixels) {
        const unsigned int clearCode = 256;
        const unsigned int endCode = 257;
        unsigned int nextCode = 258;
        unsigned int codeWidth = 9;
        std::vector<unsigned char> packed;
        unsigned int bitBuffer = 0;
        unsigned int bitCount = 0;

        const auto emitCode = [](unsigned int code, unsigned int width,
                                 std::vector<unsigned char>& output,
                                 unsigned int& bits,
                                 unsigned int& count) {
            bits |= code << count;
            count += width;
            while (count >= 8) {
                output.push_back(static_cast<unsigned char>(bits & 0xff));
                bits >>= 8;
                count -= 8;
            }
        };

        std::map<unsigned int, unsigned int> dictionary;
        emitCode(clearCode, codeWidth, packed, bitBuffer, bitCount);

        if (!pixels.empty()) {
            unsigned int prefix = pixels[0];
            for (std::size_t i = 1; i < pixels.size(); ++i) {
                const unsigned int suffix = pixels[i];
                const unsigned int key = (prefix << 8) | suffix;
                std::map<unsigned int, unsigned int>::const_iterator found =
                    dictionary.find(key);
                if (found != dictionary.end()) {
                    prefix = found->second;
                    continue;
                }

                emitCode(prefix, codeWidth, packed, bitBuffer, bitCount);
                if (nextCode < 4096) {
                    dictionary[key] = nextCode++;
                    if (nextCode > (1u << codeWidth) && codeWidth < 12) {
                        ++codeWidth;
                    }
                }
                else {
                    emitCode(clearCode, codeWidth, packed, bitBuffer, bitCount);
                    dictionary.clear();
                    nextCode = 258;
                    codeWidth = 9;
                }
                prefix = suffix;
            }
            emitCode(prefix, codeWidth, packed, bitBuffer, bitCount);
        }

        emitCode(endCode, codeWidth, packed, bitBuffer, bitCount);
        if (bitCount > 0) {
            packed.push_back(static_cast<unsigned char>(bitBuffer & 0xff));
        }
        return packed;
    }

    void setError(std::string* errorMessage, const char* message) {
        if (errorMessage) *errorMessage = message;
    }
}

GifWriter::GifWriter()
    : width_(0),
      height_(0),
      delayCentiseconds_(0),
      hasFrames_(false) {
}

GifWriter::~GifWriter() {
    if (output_.is_open()) {
        close();
    }
}

bool GifWriter::open(const std::string& filePath,
                     int width,
                     int height,
                     int delayCentiseconds,
                     std::string* errorMessage) {
    if (output_.is_open()) {
        setError(errorMessage, "A GIF output file is already open.");
        return false;
    }
    if (filePath.empty() || width <= 0 || height <= 0 ||
        width > 65535 || height > 65535) {
        setError(errorMessage, "Invalid GIF dimensions or output path.");
        return false;
    }

    width_ = width;
    height_ = height;
    delayCentiseconds_ = delayCentiseconds < 1 ? 1 :
        (delayCentiseconds > 65535 ? 65535 : delayCentiseconds);
    hasFrames_ = false;
    output_.open(filePath.c_str(), std::ios::binary | std::ios::trunc);
    if (!output_.is_open()) {
        setError(errorMessage, "Could not open the GIF output file.");
        return false;
    }

    output_.write("GIF89a", 6);
    writeWord(output_, static_cast<unsigned int>(width_));
    writeWord(output_, static_cast<unsigned int>(height_));
    output_.put(static_cast<char>(0xf7));
    output_.put(0);
    output_.put(0);

    for (unsigned int index = 0; index < 256; ++index) {
        const unsigned int red = ((index >> 5) & 7) * 255 / 7;
        const unsigned int green = ((index >> 2) & 7) * 255 / 7;
        const unsigned int blue = (index & 3) * 255 / 3;
        output_.put(static_cast<char>(red));
        output_.put(static_cast<char>(green));
        output_.put(static_cast<char>(blue));
    }

    const unsigned char loopExtension[] = {
        0x21, 0xff, 0x0b, 'N', 'E', 'T', 'S', 'C', 'A', 'P', 'E', '2', '.', '0',
        0x03, 0x01, 0x00, 0x00, 0x00
    };
    output_.write(reinterpret_cast<const char*>(loopExtension), sizeof(loopExtension));
    if (!output_) {
        setError(errorMessage, "Failed while writing the GIF header.");
        output_.close();
        return false;
    }
    if (errorMessage) errorMessage->clear();
    return true;
}

bool GifWriter::writeFrame(const std::vector<unsigned char>& rgbFrame,
                           std::string* errorMessage) {
    if (!output_.is_open()) {
        setError(errorMessage, "The GIF output file is not open.");
        return false;
    }
    const std::size_t expectedBytes = static_cast<std::size_t>(width_) * height_ * 3;
    if (rgbFrame.size() != expectedBytes) {
        setError(errorMessage, "A GIF frame has an invalid RGB buffer size.");
        return false;
    }

    output_.put(static_cast<char>(0x21));
    output_.put(static_cast<char>(0xf9));
    output_.put(static_cast<char>(0x04));
    output_.put(static_cast<char>(0x04));
    writeWord(output_, static_cast<unsigned int>(delayCentiseconds_));
    output_.put(0);
    output_.put(0);

    output_.put(static_cast<char>(0x2c));
    writeWord(output_, 0);
    writeWord(output_, 0);
    writeWord(output_, static_cast<unsigned int>(width_));
    writeWord(output_, static_cast<unsigned int>(height_));
    output_.put(static_cast<char>(0));
    output_.put(static_cast<char>(8));

    const std::vector<unsigned char> indexed = quantize(rgbFrame, width_, height_);
    writeSubBlocks(output_, encodeLzw(indexed));
    if (!output_) {
        setError(errorMessage, "Failed while writing a GIF frame.");
        return false;
    }
    hasFrames_ = true;
    if (errorMessage) errorMessage->clear();
    return true;
}

bool GifWriter::close(std::string* errorMessage) {
    if (!output_.is_open()) {
        setError(errorMessage, "The GIF output file is not open.");
        return false;
    }
    if (!hasFrames_) {
        output_.close();
        setError(errorMessage, "Cannot finish a GIF without any frames.");
        return false;
    }

    output_.put(static_cast<char>(0x3b));
    output_.close();
    if (!output_) {
        setError(errorMessage, "Failed while finishing the GIF output file.");
        return false;
    }
    if (errorMessage) errorMessage->clear();
    return true;
}

} // namespace animation
