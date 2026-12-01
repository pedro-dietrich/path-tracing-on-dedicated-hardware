#ifndef BENCHMARK_STATS_GLSL
#define BENCHMARK_STATS_GLSL

#ifndef BENCHMARK_STATS
	#define BENCHMARK_STATS 0
#endif

#if BENCHMARK_STATS
	#include "structs.glsl"

	PixelMetrics pixelBenchmark = PixelMetrics(0U, 0U, 0U, 0U);

	void benchmarkInitializeRT(uvec2 pixelCoords, uint width)
	{
		uint pixel = pixelCoords.y * width + pixelCoords.x;
		atomicExchange(pixelMetrics[pixel].rayCount, 0U);
		atomicExchange(pixelMetrics[pixel].hits, 0U);
	}

	void benchmarkRay()
	{
		pixelBenchmark.rayCount++;
	}
	void benchmarkRayRT(uvec2 pixelCoords, uint width)
	{
		atomicAdd(pixelMetrics[pixelCoords.y * width + pixelCoords.x].rayCount, 1U);
	}

	void benchmarkTestAABB()
	{
		pixelBenchmark.aabbTests++;
	}

	void benchmarkTriangleTest()
	{
		pixelBenchmark.triangleTests++;
	}

	void benchmarkHit()
	{
		pixelBenchmark.hits++;
	}
	void benchmarkHitRT(uvec2 pixelCoords, uint width)
	{
		atomicAdd(pixelMetrics[pixelCoords.y * width + pixelCoords.x].hits, 1U);
	}

	void benchmarkFinish(uvec2 pixelCoords, uint width)
	{
		pixelMetrics[pixelCoords.y * width + pixelCoords.x] = pixelBenchmark;
	}

#else
	void benchmarkInitializeRT(uvec2 pixelCoords, uint width) {}
	void benchmarkRay() {}
	void benchmarkRayRT(uvec2 pixelCoords, uint width) {}
	void benchmarkTestAABB() {}
	void benchmarkTriangleTest() {}
	void benchmarkHit() {}
	void benchmarkHitRT(uvec2 pixelCoords, uint width) {}
	void benchmarkFinish(uvec2 pixelCoords, uint width) {}
#endif

#endif
