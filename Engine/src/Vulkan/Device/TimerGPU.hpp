#pragma once

#include "Device.hpp"

namespace mtd
{
	// Handles timings in the GPU
	class TimerGPU
	{
		public:
			TimerGPU(const Device& mtdDevice, uint32_t framesInFlight);
			~TimerGPU();

			TimerGPU(const TimerGPU&) = delete;
			TimerGPU& operator=(const TimerGPU&) = delete;

			void begin(vk::CommandBuffer commandBuffer, uint32_t slot);
			void end(vk::CommandBuffer commandBuffer, uint32_t slot);

			bool readMilliseconds(uint32_t slot, double& ms) const;

		private:
			const Device& mtdDevice;
			vk::QueryPool queryPool;

			uint32_t framesInFlight = 0U;
			uint32_t validBits = 0U;
			float timestampPeriod = 0.0f;

			void checkSlot(uint32_t slot) const;
	};
}