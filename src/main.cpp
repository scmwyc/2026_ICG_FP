// ICG 2026 HW4 - animation with geometry shaders
//   ICG_2026_HW4                         play the film (SPACE pause, LEFT/RIGHT seek 1 s, ,/. one frame, R restart, ESC quit)
//   ICG_2026_HW4 --record film.mp4       render every frame off-line to a 1920x1080 60 fps video
//   ICG_2026_HW4 --shots 1.5,4,20 dir    save single frames as .bmp
#include "header/story.h"
#include "header/video_writer.h"
#include <GLFW/glfw3.h>

#ifdef _WIN32       // use the fast GPU of a laptop
extern "C" { __declspec(dllexport) unsigned long NvOptimusEnablement = 1; __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1; }
#endif

const std::string SRC = SRC_DIR;
const int FILM_W = 1920, FILM_H = 1080, FPS = 60;
float now = 0; bool paused = false;

void keyCallback(GLFWwindow* w, int key, int, int action, int) {
    if (action == GLFW_RELEASE) return;
    if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, true);
    if (key == GLFW_KEY_SPACE) paused = !paused;
    if (key == GLFW_KEY_R) now = 0;
    if (key == GLFW_KEY_LEFT) now -= 1;
    if (key == GLFW_KEY_RIGHT) now += 1;
    if (key == GLFW_KEY_COMMA) { now -= 1.f / FPS; paused = true; }
    if (key == GLFW_KEY_PERIOD) { now += 1.f / FPS; paused = true; }
    now = glm::clamp(now, 0.f, Story::LENGTH - 0.01f);
}

static void saveBMP(const std::string& path, const std::vector<unsigned char>& px) {
    unsigned char h[54] = {'B', 'M'}; int v[13] = {54 + (int)px.size(), 0, 54, 40, FILM_W, FILM_H, 1 | 32 << 16, 0, (int)px.size()};
    memcpy(h + 2, v, 52); std::ofstream o(path, std::ios::binary); o.write((char*)h, 54); o.write((const char*)px.data(), px.size());
}

int main(int argc, char** argv) {
    std::string record, dir; std::vector<float> shots;
    for (int i = 1; i + 1 < argc; i++) {
        std::string a = argv[i];
        if (a == "--record") record = argv[++i];
        else if (a == "--shots" && i + 2 < argc) { std::stringstream ss(argv[++i]); std::string s; while (getline(ss, s, ',')) shots.push_back(std::stof(s)); dir = argv[++i]; }
    }
    bool offline = !record.empty() || !shots.empty();

    if (!glfwInit()) { std::cerr << "Failed to initialize GLFW" << std::endl; return -1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    if (offline) glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    GLFWwindow* window = glfwCreateWindow(1280, 720, "ICG 2026 HW4", NULL, NULL);
    if (!window) { std::cerr << "Failed to create GLFW window" << std::endl; glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, keyCallback);
    glfwSwapInterval(offline ? 0 : 1);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) { std::cerr << "Failed to initialize GLAD" << std::endl; return -1; }
    std::cout << "GPU: " << glGetString(GL_RENDERER) << std::endl;

    Renderer renderer; renderer.init(FILM_W, FILM_H, SRC);
    Story story; story.init(renderer);
    auto draw = [&](float t) { Frame f; story.build(t, f); renderer.render(f); };
    std::vector<unsigned char> px(FILM_W * FILM_H * 4);
    auto read = [&]() { glBindFramebuffer(GL_READ_FRAMEBUFFER, renderer.finalFBO); glReadPixels(0, 0, FILM_W, FILM_H, GL_BGRA, GL_UNSIGNED_BYTE, px.data()); };

    if (!shots.empty()) {
        for (float t : shots) { draw(t); read(); char n[32]; snprintf(n, 32, "/%05.2f.bmp", t); saveBMP(dir + n, px); }
        GLenum e = glGetError(); std::cout << shots.size() << " frames saved, glGetError = " << e << std::endl;
    } else if (!record.empty()) {
        VideoWriter vw; if (!vw.open(record, FILM_W, FILM_H, FPS, 24000000)) return -1;
        int total = (int)(Story::LENGTH * FPS);
        for (int i = 0; i < total; i++) {
            draw((float)i / FPS); read(); if (!vw.frame(px.data())) return -1;
            if (i % 60 == 0) std::cout << i / 60 << " s" << std::endl;
        }
        if (!vw.close()) return -1;
        std::cout << "written: " << record << std::endl;
    } else {
        double last = glfwGetTime(), fpsT = last; int cnt = 0;
        while (!glfwWindowShouldClose(window)) {
            double c = glfwGetTime(); if (!paused) now += (float)(c - last); last = c;
            if (now >= Story::LENGTH) now = 0;
            draw(now);
            int w, h; glfwGetFramebufferSize(window, &w, &h);
            int vw = std::min(w, h * 16 / 9), vh = vw * 9 / 16;         // keep 16:9
            glViewport(0, 0, w, h); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
            glBindFramebuffer(GL_READ_FRAMEBUFFER, renderer.finalFBO);
            glBlitFramebuffer(0, 0, FILM_W, FILM_H, (w - vw) / 2, (h - vh) / 2, (w + vw) / 2, (h + vh) / 2, GL_COLOR_BUFFER_BIT, GL_LINEAR);
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glfwSwapBuffers(window); glfwPollEvents();
            if (++cnt, c - fpsT > 0.5) { char s[96]; snprintf(s, 96, "ICG 2026 HW4   %.1f s   %.0f fps", now, cnt / (c - fpsT)); glfwSetWindowTitle(window, s); cnt = 0; fpsT = c; }
        }
    }
    glfwTerminate();
    return 0;
}
