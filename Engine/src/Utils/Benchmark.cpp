#include <pch.hpp>
#include "Benchmark.hpp"

#include <filesystem>

#include "Logger.hpp"

mtd::Benchmark::Benchmark
(
	BenchmarkMode mode, UIntVec2 resolution,
	uint32_t warmupFrames, uint32_t measurementFrameCount
) : mode{mode}, resolution{resolution},
	warmupFrameCount{warmupFrames}, measurementFrameCount{measurementFrameCount}
{}

void mtd::Benchmark::configure(ResourceManager& resourceManager, UIntVec2 resolution, std::string sceneFile)
{
	this->resolution = resolution;

	gpuSamplesReceived = 0UL;
	frameSamplesReceived = 0UL;
	statisticsSamplesReceived = 0UL;
	totalRayCount = 0UL;
	totalTestsAABB = 0UL;
	totalTriangleTests = 0UL;
	totalHits = 0UL;
	totalSamples = 0UL;
	gpuSamples.clear();
	frameSamples.clear();
	gpuMemoryData.clear();

	if(sceneFile != "")
		sceneName = std::filesystem::path(sceneFile).stem().string();

	uint64_t bufferSize = (mode == BenchmarkMode::Statistics)
		? (sizeof(PixelStatistics) * resolution.x * resolution.y)
		: 16UL;

	if(resourceManager.getVulkanBuffer(gpuBenchmarkBuffer) == nullptr)
	{
		gpuBenchmarkBuffer = resourceManager.createBuffer
		(
			"Benchmark",
			GpuBufferType::Storage | GpuBufferType::TransferSource | GpuBufferType::TransferDestination,
			GpuMemoryUsage::GpuOnly,
			bufferSize
		);
	}

	if(mode != BenchmarkMode::Statistics) return;

	if(resourceManager.getVulkanBuffer(pixelDataBuffer) == nullptr)
	{
		pixelDataBuffer = resourceManager.createBuffer
		(
			"",
			GpuBufferType::TransferDestination,
			GpuMemoryUsage::CpuReadback,
			bufferSize
		);
	}
	if
	(
		resourceManager.getBufferSize(pixelDataBuffer) != bufferSize
		|| resourceManager.getBufferSize(gpuBenchmarkBuffer) != bufferSize
	)
	{
		resourceManager.resizeBuffer(pixelDataBuffer, bufferSize);
		resourceManager.resizeBuffer(gpuBenchmarkBuffer, bufferSize);
	}
}

void mtd::Benchmark::addGpuSample(double milliseconds)
{
	if(mode != BenchmarkMode::Performance) return;
	gpuSamplesReceived++;
	if(gpuSamplesReceived > warmupFrameCount && gpuSamplesReceived <= (warmupFrameCount + measurementFrameCount))
		gpuSamples.push_back(milliseconds);
}

void mtd::Benchmark::addFrameSample(double milliseconds)
{
	if(mode != BenchmarkMode::Performance) return;
	frameSamplesReceived++;
	if(frameSamplesReceived > warmupFrameCount && frameSamplesReceived <= (warmupFrameCount + measurementFrameCount))
		frameSamples.push_back(milliseconds);
}

double mtd::Benchmark::calculateSamplesPerSecond() const
{
	if(gpuSamples.empty()) return 0.0;

	const double totalMs = std::accumulate(gpuSamples.begin(), gpuSamples.end(), 0.0);
	if(totalMs <= 0.0) return 0.0;

	return 1000.0 * (static_cast<double>(resolution.x * resolution.y * gpuSamples.size()) / totalMs);
}

void mtd::Benchmark::recordReadback(const ResourceManager& resourceManager, vk::CommandBuffer commandBuffer) const
{
	if(mode != BenchmarkMode::Statistics) return;
	if(statisticsSamplesReceived >= measurementFrameCount) return;

	uint64_t dataSize = sizeof(PixelStatistics) * resolution.x * resolution.y;

	vk::Buffer gpuBuffer = resourceManager.getVulkanBuffer(gpuBenchmarkBuffer);
	vk::Buffer readbackBuffer = resourceManager.getVulkanBuffer(pixelDataBuffer);
	if(!gpuBuffer || !readbackBuffer)
	{
		LOG_ERROR("Failed to fetch GPU buffers for benchmark.");
		return;
	}

	vk::BufferMemoryBarrier2 barrier{};
	barrier.srcStageMask = vk::PipelineStageFlagBits2::eComputeShader | vk::PipelineStageFlagBits2::eRayTracingShaderKHR;
	barrier.srcAccessMask = vk::AccessFlagBits2::eShaderStorageWrite;
	barrier.dstStageMask = vk::PipelineStageFlagBits2::eTransfer;
	barrier.dstAccessMask = vk::AccessFlagBits2::eTransferRead;
	barrier.buffer = gpuBuffer;
	barrier.offset = 0UL;
	barrier.size = dataSize;

	vk::DependencyInfo dependency{};
	dependency.bufferMemoryBarrierCount = 1U;
	dependency.pBufferMemoryBarriers = &barrier;

	commandBuffer.pipelineBarrier2(dependency);

	vk::BufferCopy region{};
	region.size = dataSize;

	commandBuffer.copyBuffer(gpuBuffer, readbackBuffer, 1U, &region);

	vk::BufferMemoryBarrier2 hostBarrier{};
	hostBarrier.srcStageMask = vk::PipelineStageFlagBits2::eTransfer;
	hostBarrier.srcAccessMask = vk::AccessFlagBits2::eTransferWrite;
	hostBarrier.dstStageMask = vk::PipelineStageFlagBits2::eHost;
	hostBarrier.dstAccessMask = vk::AccessFlagBits2::eHostRead;
	hostBarrier.buffer = readbackBuffer;
	hostBarrier.offset = 0UL;
	hostBarrier.size = dataSize;

	dependency.pBufferMemoryBarriers = &hostBarrier;

	commandBuffer.pipelineBarrier2(dependency);
}

void mtd::Benchmark::collectPixelData(ResourceManager& resourceManager)
{
	if(mode != BenchmarkMode::Statistics) return;
	if(statisticsSamplesReceived >= measurementFrameCount) return;

	uint64_t pixelCount = resolution.x * resolution.y;
	std::vector<PixelStatistics> pixelData(pixelCount);
	resourceManager.copyDataFromBuffer(pixelDataBuffer, sizeof(PixelStatistics) * pixelCount, pixelData.data());

	for(const PixelStatistics& stats: pixelData)
	{
		totalRayCount += stats.rayCount;
		totalTestsAABB += stats.aabbTests;
		totalTriangleTests += stats.triangleTests;
		totalHits += stats.hits;
	}
	totalSamples += pixelData.size();
	statisticsSamplesReceived++;
}

void mtd::Benchmark::queryGpuMemory(vk::PhysicalDevice physicalDevice)
{
	if(mode != BenchmarkMode::Memory) return;

	vk::PhysicalDeviceMemoryBudgetPropertiesEXT budget{};
	vk::PhysicalDeviceMemoryProperties2 properties{};
	properties.pNext = &budget;
	physicalDevice.getMemoryProperties2(&properties);

	const vk::PhysicalDeviceMemoryProperties& memory = properties.memoryProperties;

	for(uint32_t i = 0U; i < memory.memoryHeapCount; i++)
	{
		MemoryHeapInfo info{};
		info.index = i;
		info.sizeBytes = memory.memoryHeaps[i].size;
		info.budgetBytes = budget.heapBudget[i];
		info.usageBytes = budget.heapUsage[i];
		info.deviceLocal = static_cast<bool>(memory.memoryHeaps[i].flags & vk::MemoryHeapFlagBits::eDeviceLocal);

		gpuMemoryData.push_back(info);
	}
}

void mtd::Benchmark::exportCSV() const
{
	switch(mode)
	{
		case BenchmarkMode::Performance:
			exportPerformanceCSV();
			break;
		case BenchmarkMode::Statistics:
			exportStatisticsCSV();
			break;
		case BenchmarkMode::Memory:
			exportMemoryCSV();
			break;
	}
}

void mtd::Benchmark::exportPerformanceCSV() const
{
	exportSamples(sceneName + "_gpu.csv", gpuSamples);
	exportSamples(sceneName + "_frame.csv", frameSamples);

	BenchmarkSummary gpu;
	BenchmarkSummary frame;
	summarize(gpuSamples, gpu);
	summarize(frameSamples, frame);

	std::string path = sceneName + "_performance.csv";
	std::ofstream file(path);
	if(!file)
	{
		LOG_ERROR("Cannot write CSV at \"%s\".", path.data());
		return;
	}

	file << std::setprecision(12);
	file << "metric,value\n";

	auto write = [&](const char* name, double value)
	{
		file << name << ',' << value << '\n';
	};

	write("gpu_mean_ms", gpu.mean);
	write("gpu_median_ms", gpu.median);
	write("gpu_stddev_ms", gpu.standardDeviation);
	write("gpu_min_ms", gpu.minimum);
	write("gpu_max_ms", gpu.maximum);
	write("gpu_p95_ms", gpu.p95);

	write("frame_mean_ms", frame.mean);
	write("frame_stddev_ms", frame.standardDeviation);
	write("frame_p95_ms", frame.p95);

	write("samples_per_second", calculateSamplesPerSecond());
	write("gpu_measurements", gpuSamples.size());
	write("frame_measurements", frameSamples.size());

	LOG_INFO("Saved performance CSV at \"%s\".", path.data());
}

void mtd::Benchmark::exportStatisticsCSV() const
{
	std::string path = sceneName + "_statistics.csv";
	std::ofstream file(path);
	if(!file)
	{
		LOG_ERROR("Cannot write statistics CSV at \"%s\".", path.data());
		return;
	}

	const auto average = [](double a, double b)
	{
		return (b == 0) ? 0.0 : (a / b);
	};

	file << std::setprecision(12);
	file << "metric,value\n";

	const double rays = static_cast<double>(totalRayCount);
	const double frames = static_cast<double>(measurementFrameCount);

	file << "samples," << totalSamples << '\n';
	file << "mean_rays_per_frame," << average(rays, frames) << '\n';
	file << "mean_aabb_tests_per_frame," << average(totalTestsAABB, frames) << '\n';
	file << "mean_triangle_tests_per_frame," << average(totalTriangleTests, frames) << '\n';
	file << "mean_hits_per_frame," << average(totalHits, frames) << '\n';

	const double samples = static_cast<double>(totalSamples);

	file << "rays_per_sample," << average(rays, samples) << '\n';
	file << "aabb_tests_per_ray," << average(totalTestsAABB, rays) << '\n';
	file << "triangle_tests_per_ray," << average(totalTriangleTests, rays) << '\n';

	LOG_INFO("Saved statistics CSV at \"%s\".", path.data());
}

void mtd::Benchmark::exportMemoryCSV() const
{
	std::string path = sceneName + "_gpu_memory.csv";
	std::ofstream file(path);
	if(!file)
	{
		LOG_ERROR("Cannot write GPU memory data CSV at \"%s\".", path.data());
		return;
	}

	file << "heap_index,device_local,usage,budget\n";
	file << std::setprecision(12);

	for(const MemoryHeapInfo& heap: gpuMemoryData)
		file << heap.index << ',' << heap.deviceLocal << ',' << heap.usageBytes << ',' << heap.budgetBytes << '\n';

	LOG_INFO("Saved GPU memory data CSV at \"%s\".", path.data());
}

void mtd::Benchmark::summarize(const std::vector<double>& values, BenchmarkSummary& summary)
{
	if(values.empty()) return;

	std::vector<double> sorted = values;
	std::sort(sorted.begin(), sorted.end());

	const double sum = std::accumulate(values.begin(), values.end(), 0.0);

	summary.mean = sum / values.size();
	summary.minimum = sorted.front();
	summary.maximum = sorted.back();

	const size_t n = sorted.size();
	const size_t halfN = n >> 1;

	summary.median = ((n & 1) == 0)
		? 0.5 * (sorted[halfN - 1] + sorted[halfN])
		: sorted[halfN];

	double variance = 0.0;
	for(double v : values)
		variance += (v - summary.mean) * (v - summary.mean);
	if(values.size() > 1)
		variance /= (values.size() - 1);

	summary.standardDeviation = std::sqrt(variance);

	const size_t p95Index = static_cast<size_t>(std::ceil(0.95 * n)) - 1;
	summary.p95 = sorted[p95Index];
}

void mtd::Benchmark::exportSamples(std::string_view path, const std::vector<double>& values)
{
	std::ofstream file(path.data());
	if(!file)
	{
		LOG_ERROR("Cannot write CSV at \"%s\".", path.data());
		return;
	}

	file << "sample,ms\n";
	file << std::setprecision(12);

	for(size_t i = 0; i < values.size(); i++)
		file << i << ',' << values[i] << '\n';

	LOG_INFO("Saved samples CSV at \"%s\".", path.data());
}
