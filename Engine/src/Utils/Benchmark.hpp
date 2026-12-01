#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "../AssetManager/ResourceManager.hpp"

namespace mtd
{
	// Type of data being collected
	enum class BenchmarkMode : uint8_t
	{
		Disabled,
		Performance,
		Statistics,
		Memory
	};

	// Statistics of sampled data
	struct BenchmarkSummary
	{
		double mean = 0.0;
		double median = 0.0;
		double standardDeviation = 0.0;
		double minimum = 0.0;
		double maximum = 0.0;
		double p95 = 0.0;
	};

	// Data colected for each pixel
	struct PixelStatistics
	{
		uint32_t rayCount;
		uint32_t aabbTests;
		uint32_t triangleTests;
		uint32_t hits;
	};

	// GPU memory consumption data
	struct MemoryHeapInfo
	{
		uint32_t index = 0U;
		uint64_t sizeBytes = 0UL;
		uint64_t budgetBytes = 0UL;
		uint64_t usageBytes = 0UL;
		bool deviceLocal = false;
	};

	// Collects, processes and saves data
	class Benchmark
	{
		public:
			Benchmark
			(
				BenchmarkMode mode, UIntVec2 resolution,
				uint32_t warmupFrameCount, uint32_t measurementFrameCount
			);
			~Benchmark() = default;

			Benchmark(const Benchmark&) = delete;
			Benchmark& operator=(const Benchmark&) = delete;

			// Resets and configures the GPU resources for benchmarking
			void configure(ResourceManager& resourceManager, UIntVec2 resolution, std::string sceneFile = "");

			// Feeds a single GPU sample data to the collection
			void addGpuSample(double milliseconds);
			// Feeds a single frame sample data to the collection
			void addFrameSample(double milliseconds);

			// Calculates average number of samples per second
			double calculateSamplesPerSecond() const;

			// Records data copy command from the GPU only buffer to the readback buffer
			void recordReadback(const ResourceManager& resourceManager, vk::CommandBuffer commandBuffer) const;
			// Fetches data from the readback GPU buffer and sums up the data
			void collectPixelData(ResourceManager& resourceManager);

			// Fetches GPU memory usage
			void queryGpuMemory(vk::PhysicalDevice physicalDevice);

			// Exports benchmarked data into a CSV file
			void exportCSV() const;

		private:
			// Benchmark configuration
			BenchmarkMode mode;
			UIntVec2 resolution;
			uint32_t warmupFrameCount;
			uint32_t measurementFrameCount;
			std::string sceneName;

			// Register of all collected samples
			std::vector<double> gpuSamples;
			std::vector<double> frameSamples;

			// Counter for received data
			uint64_t gpuSamplesReceived = 0UL;
			uint64_t frameSamplesReceived = 0UL;
			uint64_t statisticsSamplesReceived = 0UL;

			// GPU buffer containing benchmark data from each pixel of the rendered image
			ResourceID pixelDataBuffer = 0U;
			ResourceID gpuBenchmarkBuffer = 0U;

			// Statistics data
			uint64_t totalRayCount = 0UL;
			uint64_t totalTestsAABB = 0UL;
			uint64_t totalTriangleTests = 0UL;
			uint64_t totalHits = 0UL;
			uint64_t totalSamples = 0UL;

			// GPU memory data
			std::vector<MemoryHeapInfo> gpuMemoryData;

			// Saves performance data into a CSV file
			void exportPerformanceCSV() const;
			// Saves statistics data into a CSV file
			void exportStatisticsCSV() const;
			// Saves GPU memory data into a CSV file
			void exportMemoryCSV() const;

			// Processes the values and calculates its statistics
			static void summarize(const std::vector<double>& values, BenchmarkSummary& summary);
			// Saves the provided values in a CSV file
			static void exportSamples(std::string_view path, const std::vector<double>& values);
	};
}
