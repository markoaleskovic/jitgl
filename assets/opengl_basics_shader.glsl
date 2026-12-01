// This shader is deliberately tiny. The interesting part is in scene.cpp.

#type vertex
#version 330 core
// Runs once per vertex. These locations match glVertexAttribPointer in scene.cpp.
layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aColor;

uniform mat4 uTransform;  // set from scene.cpp before every draw call

out vec3 vColor;

void main() {
    vColor = aColor;
    gl_Position = uTransform * vec4(aPosition, 1.0);
}

#type fragment
#version 330 core
// Runs once per pixel. vColor arrives already blended between the vertices.
in vec3 vColor;
out vec4 FragColor;

uniform vec3 uTint; // @hidden

void main() {
    FragColor = vec4(vColor * uTint, 1.0);
}
