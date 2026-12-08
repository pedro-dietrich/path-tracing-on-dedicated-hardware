#version 460
#extension GL_EXT_ray_tracing : enable

#include "structs.glsl"


layout(location = 0) rayPayloadInEXT Payload payload;
layout(set = 0, binding = 9) uniform PathTracingData
{
	uint sceneNumber;
	uint padding0;
	uint padding1;
	uint padding2;
} auxData;


void main()
{
	vec3 ambientLight = vec3(0.0f);

	switch(auxData.sceneNumber)
	{
		case 4:
			if(payload.recursionDepth > 0)
				ambientLight = max(0.0f, dot(vec3(0.1732f, -0.9f, -0.4f), gl_WorldRayDirectionEXT)) * vec3(1.5f);
			break;

		case 5:
			if(payload.recursionDepth > 0)
				ambientLight = vec3(15.0f);
			else
				ambientLight = vec3(0.428f, 1.5f, 1000.0f);
			break;

		default:
			ambientLight = vec3(0.0f);
	}

	payload.light += payload.throughput * ambientLight;
}
