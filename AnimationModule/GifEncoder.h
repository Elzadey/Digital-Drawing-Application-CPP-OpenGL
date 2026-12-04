#pragma once

#include <fstream>
#include <string>
#include <vector>

namespace animation {

class GifWriter {
public:
    GifWriter();
    ~GifWriter();

    bool open(const std::string& filePath,
              int width,
              int height,
              int delayCentiseconds,
              std::string* errorMessage = nullptr);
    bool writeFrame(const std::vector<unsigned char>& rgbFrame,
                    std::string* errorMessage = nullptr);
    bool close(std::string* errorMessage = nullptr);

private:
    std::ofstream output_;
    int width_;
    int height_;
    int delayCentiseconds_;
    bool hasFrames_;
};

} // namespace animation
