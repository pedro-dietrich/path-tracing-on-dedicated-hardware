#ifndef STRUCTS
#define STRUCTS

struct Ray
{
	vec3 origin;
	vec3 direction;
};

struct Payload
{
	vec3 light;
	vec3 throughput;
	uint recursionDepth;
	uint randomState;
};

struct Vertex
{
	vec4 positionUVx;
	vec4 uvyNormal;
};

struct AABB
{
	vec3 center;
	vec3 extent;
};

struct Submesh
{
	uint indexOffset;
	uint indexCount;
	uint materialSlot;
	AABB aabb;
};

struct RenderObject
{
	mat4 transform;
	mat4 inverseTransform;
	uint materialSetID;
	uint submeshOffset;
	uint submeshCount;
	uint vertexOffset;
	AABB aabb;
};

struct SampleData
{
	vec3 weight;
	vec3 newRayDirection;
	bool valid;
};

struct ChildBVH
{
	vec3 minAABB;
	uint nodeReference;
	vec3 maxAABB;
	uint padding;
};

struct TriangleBVH
{
	uvec3 indices;
	uint materialSlot;
};

#ifdef SPONZA
struct MaterialData
{
	vec4 emissionAndIoR;
	float roughness;
	float metallic;
	uint diffuseTextureID;
	uint normalTextureID;
};

struct HitInfo
{
	vec2 bary;
	float t;
	bool hit;
	uint triangleIndex;
};

struct SurfaceData
{
	vec3 albedo;
	float roughness;
	vec3 emission;
	float metallic;
	vec3 geometricNormal;
	vec3 shadingNormal;
};
#else
struct MaterialData
{
	vec4 diffuse;
	vec4 emissionAndIoR;
	float roughness;
	float metallic;
};

struct HitInfo
{
	vec3 normal;
	float t;
	uint materialOffset;
	bool hit;
};
#endif

struct PixelMetrics
{
	uint rayCount;
	uint aabbTests;
	uint triangleTests;
	uint hits;
};

const uint LEAF_NODE = 0x80000000U;
const uint INVALID_NODE = 0xFFFFFFFFU;
const uint RAY_TRAVERSAL_STACK_SIZE = 128U;

#endif
