#include <pch.hpp>
#include "TimerGPU.hpp"

#include "../../Utils/Logger.hpp"

mtd::TimerGPU::TimerGPU(const Device& mtdDevice, uint32_t framesInFlight)
	: mtdDevice(mtdDevice), framesInFlight{framesInFlight}
{
	const vk::PhysicalDeviceProperties& properties = mtdDevice.getPhysicalDeviceProperties().properties;
	timestampPeriod = properties.limits.timestampPeriod;

	validBits = mtdDevice.getQueueFamilies().getTimestampValidBits();

	vk::QueryPoolCreateInfo queryPoolInfo
	{
		vk::QueryPoolCreateFlags(),
		vk::QueryType::eTimestamp,
		2U * framesInFlight,
		vk::QueryPipelineStatisticFlags(),
		nullptr
	};

	vk::Result result = mtdDevice.getDevice().createQueryPool(&queryPoolInfo, nullptr, &queryPool);
	if(result != vk::Result::eSuccess)
	{
		LOG_ERROR("Failed to create query pool for timestamps.");
		return;
	}
	LOG_VERBOSE("Created query pool for the GPU timer.");
}

mtd::TimerGPU::~TimerGPU()
{
	if(queryPool)
		mtdDevice.getDevice().destroyQueryPool(queryPool);
}

void mtd::TimerGPU::begin(vk::CommandBuffer commandBuffer, uint32_t slot)
{
	checkSlot(slot);
	const uint32_t firstQuery = 2U * slot;

	commandBuffer.resetQueryPool(queryPool, firstQuery, 2U);
	commandBuffer.writeTimestamp2(vk::PipelineStageFlagBits2::eTopOfPipe, queryPool, firstQuery);
}

void mtd::TimerGPU::end(vk::CommandBuffer commandBuffer, uint32_t slot)
{
	checkSlot(slot);
	const uint32_t firstQuery = 2U * slot + 1U;
	commandBuffer.writeTimestamp2(vk::PipelineStageFlagBits2::eBottomOfPipe, queryPool, firstQuery);
}

bool mtd::TimerGPU::readMilliseconds(uint32_t slot, double& ms) const
{
	checkSlot(slot);

	std::array<uint64_t, 2> timestamps;

	const vk::Result result = mtdDevice.getDevice().getQueryPoolResults
	(
		queryPool,
		2U * slot,
		2U,
		sizeof(timestamps), timestamps.data(),
		sizeof(uint64_t),
		vk::QueryResultFlagBits::e64 | vk::QueryResultFlagBits::eWait
	);

	if(result != vk::Result::eSuccess)
	{
		LOG_WARNING("GPU timestamps results are not ready. Vulkan result: %d.", result);
		return false;
	}

	uint64_t ticks = timestamps[1] - timestamps[0];

	if(validBits < 64U)
	{
		const uint64_t mask = (1UL << validBits) - 1UL;
		ticks &= mask;
	}

	ms = static_cast<double>(ticks) * static_cast<double>(timestampPeriod) * 1e-6;

	return true;
}

void mtd::TimerGPU::checkSlot(uint32_t slot) const
{
	if(slot >= framesInFlight)
		LOG_WARNING("Invalid GPU timer slot");
}
