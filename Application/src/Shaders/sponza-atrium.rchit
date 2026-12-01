#version 460
#extension GL_EXT_ray_tracing : enable
#extension GL_EXT_nonuniform_qualifier : require

#define SPONZA
#include "structs.glsl"
#include "utils.glsl"
#include "brdf.glsl"


hitAttributeEXT vec2 attributes;

layout(location = 0) rayPayloadInEXT Payload payload;

layout(push_constant) uniform PushConstant
{
	uint accumulatedFrames;
} renderingInfo;

layout(set = 0, binding = 1) readonly buffer VertexBuffer
{
	Vertex vertices[];
};
layout(set = 0, binding = 2) readonly buffer IndexBuffer
{
	uint indices[];
};
layout(set = 0, binding = 3) readonly buffer Submeshes
{
	Submesh submeshes[];
};
layout(std430, set = 0, binding = 4) readonly buffer Materials
{
	MaterialData materialData[];
};
layout(set = 0, binding = 5) readonly buffer MaterialIndexing
{
	uint materialOffsets[];
};
layout(set = 0, binding = 6) readonly buffer MaterialSets
{
	uint materialIDs[];
};
layout(set = 0, binding = 7) readonly buffer RenderObjects
{
	RenderObject instances[];
};
layout(set = 0, binding = 8) uniform accelerationStructureEXT accelerationStructure;
layout(set = 0, binding = 9) uniform PathTracingData
{
	uint sceneNumber;
	uint maxRecursionDepth;
	uint padding1;
	uint padding2;
} auxData;
layout(set = 0, binding = 10) buffer Benchmark
{
	PixelMetrics pixelMetrics[];
};
layout(set = 0, binding = 11) uniform sampler2D textures[43];

#include "surface.glsl"
#include "benchmark.glsl"


void main()
{
	benchmarkHitRT(gl_LaunchIDEXT.xy, gl_LaunchSizeEXT.x);

	RenderObject instance = instances[gl_InstanceCustomIndexEXT];
	Submesh submesh = submeshes[instance.submeshOffset + gl_GeometryIndexEXT];
	uint indexOffset = submesh.indexOffset + 3U * gl_PrimitiveID;
	uvec3 triangleIndices = uvec3(indices[indexOffset], indices[indexOffset + 1], indices[indexOffset + 2]);

	uint materialID = materialIDs[instance.materialSetID + submesh.materialSlot];
	MaterialData material = materialData[materialOffsets[materialID] / 2U];

	SurfaceData surface = getSurfaceData
	(
		instances[gl_InstanceCustomIndexEXT], triangleIndices, material, attributes.xy, gl_WorldRayDirectionEXT
	);

	payload.light += payload.throughput * surface.emission;

	if(payload.recursionDepth < auxData.maxRecursionDepth)
	{
		SampleData sampleData = sampleBRDF
		(
			-gl_WorldRayDirectionEXT, surface.shadingNormal, payload.randomState,
			surface.albedo, surface.roughness, surface.metallic
		);
		if(!sampleData.valid) return;

		Ray newRay;
		newRay.origin = gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT * gl_HitTEXT;
		newRay.direction = sampleData.newRayDirection;

		payload.throughput *= sampleData.weight;
		payload.recursionDepth++;

		if(russianRoulette(payload.recursionDepth, payload.throughput, payload.randomState)) return;

		benchmarkRayRT(gl_LaunchIDEXT.xy, gl_LaunchSizeEXT.x);
		traceRayEXT
		(
			accelerationStructure,
			gl_RayFlagsOpaqueEXT,
			0xFF,
			0, 0,
			0,
			newRay.origin, 1e-3f,
			newRay.direction, 1e6f,
			0
		);
	}
}
