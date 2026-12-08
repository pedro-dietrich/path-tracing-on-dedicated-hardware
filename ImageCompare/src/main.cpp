#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

struct Image
{
    int width = 0;
    int height = 0;
    std::vector<uint8_t> rgb;
};

struct ErrorStats
{
    long double sumAbs = 0.0L;
    long double sumSquared = 0.0L;
    double maxAbs = 0.0;

    void add(double a, double b)
    {
        const double difference = std::abs(a - b);
        sumAbs += difference;
        sumSquared += difference * difference;
        maxAbs = std::max(maxAbs, difference);
    }

    double mae(size_t count) const
    {
        return static_cast<double>(sumAbs / count);
    }
    double mse(size_t count) const
    {
        return static_cast<double>(sumSquared / count);
    }
    double rmse(size_t count) const
    {
        return std::sqrt(mse(count));
    }
    double psnr(size_t count) const
    {
        const double value = mse(count);
        return value == 0.0 ? std::numeric_limits<double>::infinity() : 10.0 * std::log10(1.0 / value);
    }
};

struct Result
{
    ErrorStats png;
    ErrorStats linear;
    uint64_t exactPixels = 0UL;
    uint64_t above1 = 0UL;
    uint64_t above5 = 0UL;
    uint64_t above16 = 0UL;
    std::vector<uint8_t> differenceRgb;
};

Image loadPng(const fs::path& path)
{
    if(stbi_is_16_bit(path.string().c_str()))
        throw std::runtime_error("16-bit PNG not supported: " + path.string());

    int width = 0;
    int height = 0;
    int sourceChannels = 0;

    std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> data
    {
        stbi_load(path.string().c_str(), &width, &height, &sourceChannels, 3),
        &stbi_image_free
    };
    if(!data || width <= 0 || height <= 0)
    {
        throw std::runtime_error
        (
            "Cannot read image '" + path.string() + "': "
            + (stbi_failure_reason() ? stbi_failure_reason() : "unknown error")
        );
    }
    const size_t size = static_cast<size_t>(width) * static_cast<size_t>(height) * 3;
    Image image{width, height, {}};
    image.rgb.assign(data.get(), data.get() + size);

    return image;
}

double toLinear(double srgb)
{
    return srgb <= 0.04045 ? srgb / 12.92 : std::pow((srgb + 0.055) / 1.055, 2.4);
}

Result compare(const Image& a, const Image& b, int amplification)
{
    if(a.width != b.width || a.height != b.height)
        throw std::runtime_error("Images have different dimensions.");

    Result result;
    result.differenceRgb.resize(a.rgb.size());

    for(std::size_t i = 0; i < a.rgb.size(); i += 3)
    {
        int greatestChannelDifference = 0;
        for(int channel = 0; channel < 3; channel++)
        {
            const int va = a.rgb[i + channel];
            const int vb = b.rgb[i + channel];
            const int difference = std::abs(va - vb);
            greatestChannelDifference = std::max(greatestChannelDifference, difference);

            const double na = va / 255.0;
            const double nb = vb / 255.0;
            result.png.add(na, nb);
            result.linear.add(toLinear(na), toLinear(nb));

            result.differenceRgb[i + channel] = static_cast<uint8_t>(std::min(255, amplification * difference));
        }
        result.exactPixels += greatestChannelDifference == 0;
        result.above1 += greatestChannelDifference > 1;
        result.above5 += greatestChannelDifference > 5;
        result.above16 += greatestChannelDifference > 16;
    }
    return result;
}

void writeReport
(
    const fs::path& path, const Image& image,
    const Result& r, int amplification,
    const fs::path& input1, const fs::path& input2
)
{
    std::ofstream file(path);
    if(!file)
        throw std::runtime_error("Cannot create report: " + path.string());

    const size_t pixels = static_cast<size_t>(image.width) * image.height;
    const size_t samples = 3 * pixels;
    const auto pct = [pixels](uint64_t n)
    {
        return 100.0 * static_cast<double>(n) / static_cast<double>(pixels);
    };

    file << std::setprecision(12);
    file << "Input Compute: " << input1.string() << '\n'
        << "Input Ray Tracing: " << input2.string() << '\n'
        << "Width: " << image.width << '\n'
        << "Height: " << image.height << '\n'
        << "Pixels: " << pixels << '\n'
        << "Analyzed channels: RGB (alpha ignored)\n"
        << "Assumed transfer function: sRGB\n"
        << "Difference image: per-channel absolute 8-bit difference x "
        << amplification << ", clamped to 255\n\n";

    auto writeMetrics = [&](const char* label, const ErrorStats& stats)
    {
        file << '[' << label << "]\n"
            << "MAE (0..1): " << stats.mae(samples) << '\n'
            << "MSE (0..1 squared): " << stats.mse(samples) << '\n'
            << "RMSE (0..1): " << stats.rmse(samples) << '\n'
            << "PSNR (dB): " << stats.psnr(samples) << '\n'
            << "Maximum absolute channel difference (0..1): "
            << stats.maxAbs << "\n\n";
    };
    writeMetrics("PNG encoded RGB", r.png);
    writeMetrics("Linearized RGB after inverse sRGB transfer", r.linear);

    file << "[Pixel differences based on original 8-bit PNG]\n"
        << "Exactly equal pixels (%): " << pct(r.exactPixels) << '\n'
        << "Pixels with any channel difference > 1/255 (%): " << pct(r.above1) << '\n'
        << "Pixels with any channel difference > 5/255 (%): " << pct(r.above5) << '\n'
        << "Pixels with any channel difference > 16/255 (%): " << pct(r.above16) << '\n';
    if(!file)
        throw std::runtime_error("Failed while writing report.");
}

int main(int argc, char** argv)
{
    try
    {
        if(argc != 5)
        {
            std::cerr << "Usage: image_compare compute.png rt.png difference.png report.txt\n";
            return 1;
        }
        const fs::path computePath = argv[1];
        const fs::path rtPath = argv[2];
        const fs::path differencePath = argv[3];
        const fs::path reportPath = argv[4];

        auto normalized = [](const fs::path& p)
        {
            return fs::absolute(p).lexically_normal();
        };

        if
        (
            normalized(differencePath) == normalized(computePath)
            || normalized(differencePath) == normalized(rtPath)
            || normalized(reportPath) == normalized(computePath)
            || normalized(reportPath) == normalized(rtPath)
            || normalized(reportPath) == normalized(differencePath)
        ) throw std::runtime_error("Input and output paths must be distinct");

        const Image compute = loadPng(computePath);
        const Image rt = loadPng(rtPath);
        constexpr int amplification = 16;
        const Result result = compare(compute, rt, amplification);

        if(!stbi_write_png
        (
            differencePath.string().c_str(), compute.width,
            compute.height, 3, result.differenceRgb.data(),
            3 * compute.width
        )) throw std::runtime_error("Cannot write difference PNG");

        writeReport(reportPath, compute, result, amplification, computePath, rtPath);
        std::cout << "Difference PNG: " << differencePath << '\n'
            << "Report: " << reportPath << '\n'
            << "MAE (PNG RGB): " << result.png.mae(compute.rgb.size()) << '\n'
            << "PSNR (PNG RGB): " << result.png.psnr(compute.rgb.size()) << " dB\n";
    }
    catch(const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}
