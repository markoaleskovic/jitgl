// =============================================================================
//  OPENGL BASICS: a ring of cubes, driven entirely from C++
//
//  Change something, stop typing for two seconds, and the scene reloads.
//  Look for "TRY" comments: each one is a small experiment. Undo it with Ctrl+Z.
//
//  The journey of a cube, in the order you will meet it below:
//    1. Settings   numbers to play with
//    2. Vertices   describe a shape in memory
//    3. init()     copy that shape to the GPU and explain its layout
//    4. update()   change values over time
//    5. render     clear, set state, then draw each cube
//    6. shutdown() give the GPU memory back
//    7. Math       matrix helpers; safe to ignore at first
// =============================================================================


// -----------------------------------------------------------------------------
// 1. SETTINGS: start here
// -----------------------------------------------------------------------------
const int   kCubeCount      = 24;     // TRY: 6, then 60
const float kRingRadius     = 3.0f;   // TRY: 1.0f to make the cubes overlap
const float kCubeSize       = 0.55f;
const float kWaveHeight     = 0.6f;   // TRY: 0.0f for a flat ring
const float kSpinSpeed      = 0.6f;   // radians per second; TRY: -2.0f

const float kCameraHeight   = 3.0f;   // TRY: 0.0f (side view) or 9.0f (from above)
const float kCameraDistance = 7.5f;
const float kFieldOfView    = 50.0f;  // degrees; TRY: 100.0f for a wide-angle lens

const float kBackground[3]  = { 0.06f, 0.07f, 0.11f };  // red, green, blue from 0 to 1

// How the GPU joins up the vertices.
// TRY: GL_POINTS (corners only) or GL_LINES (every two indices make a line)
const GLenum kDrawMode      = GL_TRIANGLES;

const bool  kWireframe      = false;  // TRY: true to see that everything is triangles
const bool  kDepthTest      = true;   // TRY: both false. Cubes look inside out, because
const bool  kCullBackFaces  = true;   // whatever is drawn last wins, near or far.


// -----------------------------------------------------------------------------
// 2. VERTICES: a shape is just numbers
// -----------------------------------------------------------------------------
// Each vertex holds a position and a color. The GPU blends the colors across
// each triangle, which is where the gradients come from.
struct Vertex {
    float x, y, z;
    float r, g, b;
};

// The eight corners of a cube.
// TRY: change corner 2 to  1.5f, 1.5f, 1.5f  and watch every cube grow a spike.
// TRY: set x and z to 0.0f in corners 2, 3, 6 and 7 to turn cubes into pyramids.
const Vertex kVertices[] = {
    //  x      y      z       r     g     b
    { -0.5f, -0.5f,  0.5f,  0.2f, 0.2f, 1.0f },  // 0  bottom left  front
    {  0.5f, -0.5f,  0.5f,  1.0f, 0.2f, 1.0f },  // 1  bottom right front
    {  0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f },  // 2  top    right front
    { -0.5f,  0.5f,  0.5f,  0.2f, 1.0f, 1.0f },  // 3  top    left  front
    { -0.5f, -0.5f, -0.5f,  0.2f, 0.2f, 0.2f },  // 4  bottom left  back
    {  0.5f, -0.5f, -0.5f,  1.0f, 0.2f, 0.2f },  // 5  bottom right back
    {  0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 0.2f },  // 6  top    right back
    { -0.5f,  0.5f, -0.5f,  0.2f, 1.0f, 0.2f },  // 7  top    left  back
};

// Triangles refer to corners by number, so each corner is stored only once.
// Seen from outside, every triangle runs counter-clockwise. That "winding" is
// how OpenGL tells the front of a triangle from the back.
// TRY: set kCubeCount to 8 and kCubeSize to 1.2f for a close look, then swap two
//      numbers in one triangle. It now faces inward and is culled, leaving a
//      hole. Setting kCullBackFaces to false brings it back.
const unsigned int kIndices[] = {
    0, 1, 2,   2, 3, 0,   // front
    1, 5, 6,   6, 2, 1,   // right
    5, 4, 7,   7, 6, 5,   // back
    4, 0, 3,   3, 7, 4,   // left
    3, 2, 6,   6, 7, 3,   // top
    4, 5, 1,   1, 0, 4,   // bottom
};
const int kIndexCount = sizeof(kIndices) / sizeof(kIndices[0]);


// -----------------------------------------------------------------------------
// Persistent slots. Your variables vanish on every reload; these do not.
// Slot 0 must hold the shader program, because JITGL looks for it there.
// -----------------------------------------------------------------------------
enum IntSlot   { PROGRAM = 0, VAO, VBO, EBO, LOC_TRANSFORM, LOC_TINT };
enum FloatSlot { SPIN_ANGLE = 0 };

// Defined in step 7.
struct Mat4 { float m[16]; };
Mat4 operator*(const Mat4& a, const Mat4& b);
Mat4 perspective(float fovDegrees, float aspect, float zNear, float zFar);
Mat4 translate(float x, float y, float z);
Mat4 scale(float s);
Mat4 rotateX(float radians);
Mat4 rotateY(float radians);


// -----------------------------------------------------------------------------
// 3. init(): runs once after every reload
// -----------------------------------------------------------------------------
extern "C" void init(EngineContext* ctx) {
    // Compile shader.glsl and link both halves into one program.
    GLuint vertexShader   = jit_compile_shader(GL_VERTEX_SHADER, JIT_WORKSPACE_VERTEX_SHADER);
    GLuint fragmentShader = jit_compile_shader(GL_FRAGMENT_SHADER, JIT_WORKSPACE_FRAGMENT_SHADER);
    GLuint program = jit_link_program(vertexShader, fragmentShader);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // Ask OpenGL for three objects. It hands back ID numbers, not pointers.
    GLuint vao, vbo, ebo;
    glGenVertexArrays(1, &vao);  // remembers the layout described below
    glGenBuffers(1, &vbo);       // holds the vertices
    glGenBuffers(1, &ebo);       // holds the indices

    // OpenGL works on whatever is currently "bound". Bind, then upload.
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(kVertices), kVertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(kIndices), kIndices, GL_STATIC_DRAW);

    // The GPU only sees raw bytes, so describe each piece of a Vertex. The first
    // argument matches "layout (location = N)" in shader.glsl.
    glEnableVertexAttribArray(0);  // position: 3 floats at the start of Vertex
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, x));

    // TRY: comment out the next line. Without color data the cubes turn black.
    glEnableVertexAttribArray(1);  // color: 3 floats, starting at r
    // TRY: change offsetof(Vertex, r) to offsetof(Vertex, x). Positions are now
    //      read as colors, and OpenGL does not complain.
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, r));

    glBindVertexArray(0);

    STATE_I(PROGRAM)       = program;
    STATE_I(VAO)           = vao;
    STATE_I(VBO)           = vbo;
    STATE_I(EBO)           = ebo;
    STATE_I(LOC_TRANSFORM) = (uint32_t)glGetUniformLocation(program, "uTransform");
    STATE_I(LOC_TINT)      = (uint32_t)glGetUniformLocation(program, "uTint");

    std::printf("[Basics] Uploaded %d vertices and %d triangles\n",
                (int)(sizeof(kVertices) / sizeof(kVertices[0])), kIndexCount / 3);
}


// -----------------------------------------------------------------------------
// 4. update(): runs every frame, before drawing
// -----------------------------------------------------------------------------
extern "C" void update(EngineContext* ctx) {
    // deltaTime is the length of the last frame in seconds. Multiplying by it
    // gives the same speed on a slow computer as on a fast one.
    // The angle survives reloads, so changing kSpinSpeed never makes it jump.
    STATE_F(SPIN_ANGLE) += kSpinSpeed * ctx->deltaTime;
}


// -----------------------------------------------------------------------------
// 5. renderFrame(): runs every frame
// -----------------------------------------------------------------------------
extern "C" void renderFrame(EngineContext* ctx) {
    // Wipe the previous frame, both its colors and its depth values.
    // TRY: remove "| GL_DEPTH_BUFFER_BIT". Nothing changes, because JITGL also
    //      clears before calling you. In your own program most of the cubes would disappear.
    glViewport(0, 0, ctx->width, ctx->height);
    glClearColor(kBackground[0], kBackground[1], kBackground[2], 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // OpenGL is a state machine: these switches stay on until you change them.
    if (kDepthTest)     glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
    if (kCullBackFaces) glEnable(GL_CULL_FACE);  else glDisable(GL_CULL_FACE);
    glPolygonMode(GL_FRONT_AND_BACK, kWireframe ? GL_LINE : GL_FILL);
    glPointSize(8.0f);

    glUseProgram(STATE_I(PROGRAM));
    glBindVertexArray(STATE_I(VAO));

    // There is no camera in OpenGL. "Moving the camera back" really means
    // moving the whole world forward, away from the viewer (toward -z).
    const float aspect = ctx->height > 0 ? (float)ctx->width / (float)ctx->height : 1.0f;
    const Mat4 projection = perspective(kFieldOfView, aspect, 0.1f, 100.0f);
    const Mat4 view = translate(0.0f, 0.0f, -std::sqrt(kCameraDistance * kCameraDistance +
                                                      kCameraHeight * kCameraHeight))
                    * rotateX(std::atan2(kCameraHeight, kCameraDistance));

    // One draw call per cube. The vertices never change; only the transform does.
    for (int i = 0; i < kCubeCount; ++i) {
        const float fraction = (float)i / (float)kCubeCount;   // 0 to 1 around the ring
        const float angle    = fraction * 6.2832f + STATE_F(SPIN_ANGLE);
        const float height   = std::sin(fraction * 6.2832f * 3.0f + ctx->time * 2.0f) * kWaveHeight;

        // Read right to left: shrink, tumble, push out to the ring, then orbit.
        // TRY: swap  rotateY(angle)  and  translate(...).  Order matters!
        const Mat4 model = rotateY(angle)
                         * translate(kRingRadius, height, 0.0f)
                         * rotateX(ctx->time + fraction * 6.2832f)
                         * scale(kCubeSize);

        const Mat4 transform = projection * view * model;
        glUniformMatrix4fv((GLint)STATE_I(LOC_TRANSFORM), 1, GL_FALSE, transform.m);

        // Uniforms can change between draw calls, so each cube gets its own tint.
        // TRY: replace all three values with 1.0f to see the raw vertex colors.
        glUniform3f((GLint)STATE_I(LOC_TINT),
                    0.6f + 0.4f * std::cos(6.2832f * fraction),
                    0.6f + 0.4f * std::cos(6.2832f * (fraction + 0.33f)),
                    0.6f + 0.4f * std::cos(6.2832f * (fraction + 0.67f)));

        // TRY: kIndexCount / 2  draws only the first half of the triangles.
        glDrawElements(kDrawMode, kIndexCount, GL_UNSIGNED_INT, nullptr);
    }

    // Leave the state machine tidy for other workspaces.
    glBindVertexArray(0);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glPointSize(1.0f);
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);

    // CHALLENGES
    //   A. Give each cube its own size. Hint: scale(kCubeSize * something).
    //   B. Add a second, smaller ring with another loop.
    //   C. Draw one big cube in the center, spinning on its own.
    //   D. Replace the cube with a shape of your own. A tetrahedron needs
    //      4 vertices and 4 triangles.
}


// -----------------------------------------------------------------------------
// 6. shutdown(): runs before the next reload, and when you switch workspace
// -----------------------------------------------------------------------------
extern "C" void shutdown(EngineContext* ctx) {
    // Everything created in init() is deleted here, or it would leak on every
    // reload. C++ does not do this for you: OpenGL objects are only numbers.
    glDeleteVertexArrays(1, &STATE_I(VAO));
    glDeleteBuffers(1, &STATE_I(VBO));
    glDeleteBuffers(1, &STATE_I(EBO));
    glDeleteProgram(STATE_I(PROGRAM));

    STATE_I(PROGRAM) = STATE_I(VAO) = STATE_I(VBO) = STATE_I(EBO) = 0;
}


// -----------------------------------------------------------------------------
// 7. MATH: each matrix moves points in one simple way; multiplying combines them
// -----------------------------------------------------------------------------
// OpenGL stores matrices column by column, so m[12], m[13], m[14] is the
// translation.
Mat4 operator*(const Mat4& a, const Mat4& b) {
    Mat4 out;
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            float sum = 0.0f;
            for (int k = 0; k < 4; ++k) {
                sum += a.m[k * 4 + row] * b.m[col * 4 + k];
            }
            out.m[col * 4 + row] = sum;
        }
    }
    return out;
}

Mat4 translate(float x, float y, float z) {
    return {{ 1, 0, 0, 0,   0, 1, 0, 0,   0, 0, 1, 0,   x, y, z, 1 }};
}

Mat4 scale(float s) {
    return {{ s, 0, 0, 0,   0, s, 0, 0,   0, 0, s, 0,   0, 0, 0, 1 }};
}

Mat4 rotateX(float radians) {
    const float c = std::cos(radians), s = std::sin(radians);
    return {{ 1, 0, 0, 0,   0, c, s, 0,   0, -s, c, 0,   0, 0, 0, 1 }};
}

Mat4 rotateY(float radians) {
    const float c = std::cos(radians), s = std::sin(radians);
    return {{ c, 0, -s, 0,   0, 1, 0, 0,   s, 0, c, 0,   0, 0, 0, 1 }};
}

// Makes distant things smaller by moving depth into w; the GPU then divides by w.
Mat4 perspective(float fovDegrees, float aspect, float zNear, float zFar) {
    const float f = 1.0f / std::tan(fovDegrees * 3.14159f / 360.0f);
    const float a = (zFar + zNear) / (zNear - zFar);
    const float b = 2.0f * zFar * zNear / (zNear - zFar);
    return {{ f / aspect, 0, 0, 0,   0, f, 0, 0,   0, 0, a, -1,   0, 0, b, 0 }};
}
