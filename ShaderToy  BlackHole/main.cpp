// Build tips:
// Linux:   g++ -std=c++17 main.cpp -lglfw -ldl -lX11 -lpthread -lXrandr -lXi -o Singularity
// macOS:   clang++ -std=c++17 main.cpp -lglfw -framework OpenGL -o Singularity
// Windows (MinGW): g++ -std=c++17 main.cpp -lglfw3 -lopengl32 -lgdi32 -o Singularity
// Make sure GLAD (generated for OpenGL 3.3 core) headers/sources are available.
// If you have glad.c, add it to the build:  g++ main.cpp glad.c ...

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <iostream>
#include <vector>
#include <string>

static void glfw_error_callback(int code, const char* desc){
    std::cerr << "[GLFW] Error " << code << ": " << desc << "\n";
}

static void framebuffer_size_callback(GLFWwindow* window, int width, int height){
    glViewport(0, 0, width, height);
}

static GLuint compileShader(GLenum type, const char* src){
    GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, nullptr);
    glCompileShader(sh);
    GLint ok = 0; glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if(!ok){
        GLint len=0; glGetShaderiv(sh, GL_INFO_LOG_LENGTH, &len);
        std::vector<char> log(len);
        glGetShaderInfoLog(sh, len, nullptr, log.data());
        std::cerr << (type==GL_VERTEX_SHADER?"[Vertex]":"[Fragment]") << " compile log:\n" << log.data() << "\n";
        glDeleteShader(sh); return 0;
    }
    return sh;
}

static GLuint linkProgram(GLuint vs, GLuint fs){
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    GLint ok=0; glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if(!ok){
        GLint len=0; glGetProgramiv(prog, GL_INFO_LOG_LENGTH, &len);
        std::vector<char> log(len);
        glGetProgramInfoLog(prog, len, nullptr, log.data());
        std::cerr << "[Program] link log:\n" << log.data() << "\n";
        glDeleteProgram(prog); return 0;
    }
    return prog;
}

int main(){
    glfwSetErrorCallback(glfw_error_callback);
    if(!glfwInit()){ std::cerr << "Failed to init GLFW\n"; return -1; }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    const int startW = 1200, startH = 800;
    GLFWwindow* win = glfwCreateWindow(startW, startH, "Singularity (GLSL)", nullptr, nullptr);
    if(!win){ std::cerr << "Failed to create window\n"; glfwTerminate(); return -1; }
    glfwMakeContextCurrent(win);
    glfwSetFramebufferSizeCallback(win, framebuffer_size_callback);
    glfwSwapInterval(1); // vsync

    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){
        std::cerr << "Failed to load GL with GLAD\n"; return -1; }

    GLuint vao; glGenVertexArrays(1, &vao); glBindVertexArray(vao);

    const char* vsrc = R"GLSL(
#version 330 core
void main(){
    const vec2 verts[3] = vec2[3]( vec2(-1.0,-1.0), vec2(3.0,-1.0), vec2(-1.0,3.0) );
    gl_Position = vec4(verts[gl_VertexID], 0.0, 1.0);
}
)GLSL";

    const char* fsrc = R"GLSL(
#version 330 core
out vec4 FragColor;
uniform vec3 iResolution;
uniform float iTime;

void mainImage(out vec4 O, vec2 F)
{
    float i = .2, a;
    vec2 r = iResolution.xy,
         p = (F+F - r) / r.y / .7,
         d = vec2(-1,1),
         b = p - i*d,
         c = p * mat2(1, 1,
                      d.x/(.1 + i/dot(b,b)),
                      d.y/(.1 + i/dot(b,b)));

    a = dot(c,c);
    float angle = 0.5*log(a) + iTime*i;
    mat2 rot = mat2(cos(angle), -sin(angle),
                    sin(angle),  cos(angle));
    vec2 v = (c * rot) / i;
    vec2 w = vec2(0.0);

    for(; i++<9.; w += 1.+sin(v))
        v += .7*sin(v.yx*i + iTime)/i + .5;

    i = length( sin(v/.3)*.4 + c*(3.+d) );

    O = 1. - exp(
        -exp(c.x * vec4(.6,-.4,-1,0))
        / w.xyyx
        / (2. + i*i/4. - i)
        / (.5 + 1. / a)
        / (.03 + abs(length(p)-.7))
    );
}

void main() {
    mainImage(FragColor, gl_FragCoord.xy);
}
)GLSL";

    GLuint vs = compileShader(GL_VERTEX_SHADER, vsrc);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fsrc);
    if(!vs || !fs){ std::cerr << "Shader compilation failed.\n"; return -1; }

    GLuint prog = linkProgram(vs, fs);
    glDeleteShader(vs); glDeleteShader(fs);
    if(!prog){ std::cerr << "Program link failed.\n"; return -1; }

    GLint locRes = glGetUniformLocation(prog, "iResolution");
    GLint locTime = glGetUniformLocation(prog, "iTime");

    while(!glfwWindowShouldClose(win)){
        glfwPollEvents();

        int w, h; glfwGetFramebufferSize(win, &w, &h);
        glViewport(0, 0, w, h);

        glUseProgram(prog);
        glUniform3f(locRes, (float)w, (float)h, 1.0f);
        glUniform1f(locTime, (float)glfwGetTime());

        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        glfwSwapBuffers(win);
    }

    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(prog);
    glfwDestroyWindow(win);
    glfwTerminate();
    return 0;
}
