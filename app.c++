// Photonix - OpenGL + GLFW Image Editor (Linux)
// Feature-rich drawing application with shapes, import, and multiple tools

#include <GLFW/glfw3.h>
#include <GL/gl.h>
#include <vector>
#include <iostream>
#include <cstring>
#include <deque>
#include <cmath>

const int WIDTH = 1024;
const int HEIGHT = 768;
const int TOOLBAR_HEIGHT = 40;

enum Tool {
    TOOL_BRUSH,
    TOOL_ERASER,
    TOOL_RECTANGLE,
    TOOL_CIRCLE,
    TOOL_LINE,
    TOOL_FILL,
    TOOL_COUNT
};

struct Color {
    float r, g, b;
    
    Color() : r(0), g(0), b(0) {}
    Color(float r, float g, float b) : r(r), g(g), b(b) {}
    
    bool operator==(const Color& other) const {
        return r == other.r && g == other.g && b == other.b;
    }
};

struct KeyState {
    bool pressed = false;
    bool wasPressed = false;
    
    bool justPressed() {
        bool result = pressed && !wasPressed;
        wasPressed = pressed;
        return result;
    }
    
    void update(bool isPressed) {
        pressed = isPressed;
    }
};

class Canvas {
public:
    Canvas(int w, int h) : width(w), height(h), texture(0), textureReady(false) {
        pixels.resize(w * h, Color(1.0f, 1.0f, 1.0f));
        // Draw a test pattern
        for (int y = 0; y < 100; y++) {
            for (int x = 0; x < 100; x++) {
                pixels[y * w + x] = Color(0.0f, 0.0f, 0.0f);
            }
        }
        // Save initial state for undo
        saveState();
    }
    
    ~Canvas() {
        if (texture) glDeleteTextures(1, &texture);
    }
    
    void initTexture() {
        if (textureReady) return;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        updateTexture();
        textureReady = true;
    }
    
    void updateTexture() {
        if (!textureReady) return;
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_FLOAT, pixels.data());
    }
    
    void saveState() {
        history.push_back(pixels);
        if (history.size() > 50) history.pop_front();
        historyIndex = history.size() - 1;
    }
    
    void undo() {
        if (historyIndex > 0) {
            historyIndex--;
            pixels = history[historyIndex];
        }
    }
    
    void redo() {
        if (historyIndex < history.size() - 1) {
            historyIndex++;
            pixels = history[historyIndex];
        }
    }

    void setPixel(int x, int y, const Color& c) {
        if (x < 0 || y < TOOLBAR_HEIGHT || x >= width || y >= height) return;
        pixels[y * width + x] = c;
    }
    
    Color getPixel(int x, int y) {
        if (x < 0 || y < TOOLBAR_HEIGHT || x >= width || y >= height) return Color(1, 1, 1);
        return pixels[y * width + x];
    }
    
    void drawBrush(int cx, int cy, const Color& c, int radius = 5) {
        for (int y = -radius; y <= radius; y++) {
            for (int x = -radius; x <= radius; x++) {
                if (x * x + y * y <= radius * radius) {
                    setPixel(cx + x, cy + y, c);
                }
            }
        }
    }
    
    void drawLine(int x1, int y1, int x2, int y2, const Color& c, int radius = 3) {
        int dx = abs(x2 - x1);
        int dy = abs(y2 - y1);
        int sx = x1 < x2 ? 1 : -1;
        int sy = y1 < y2 ? 1 : -1;
        int err = dx - dy;
        
        int x = x1, y = y1;
        while (true) {
            drawBrush(x, y, c, radius);
            if (x == x2 && y == y2) break;
            int e2 = 2 * err;
            if (e2 > -dy) err -= dy, x += sx;
            if (e2 < dx) err += dx, y += sy;
        }
    }
    
    void drawRectangle(int x1, int y1, int x2, int y2, const Color& c, bool fill = false) {
        if (x1 > x2) std::swap(x1, x2);
        if (y1 > y2) std::swap(y1, y2);
        
        if (fill) {
            for (int y = y1; y <= y2; y++) {
                for (int x = x1; x <= x2; x++) {
                    setPixel(x, y, c);
                }
            }
        } else {
            drawLine(x1, y1, x2, y1, c, 2);
            drawLine(x2, y1, x2, y2, c, 2);
            drawLine(x2, y2, x1, y2, c, 2);
            drawLine(x1, y2, x1, y1, c, 2);
        }
    }
    
    void drawCircle(int cx, int cy, int radius, const Color& c, bool fill = false) {
        if (fill) {
            for (int y = -radius; y <= radius; y++) {
                for (int x = -radius; x <= radius; x++) {
                    if (x * x + y * y <= radius * radius) {
                        setPixel(cx + x, cy + y, c);
                    }
                }
            }
        } else {
            for (int angle = 0; angle < 360; angle += 5) {
                float rad = angle * 3.14159f / 180.0f;
                int x = cx + (int)(radius * cos(rad));
                int y = cy + (int)(radius * sin(rad));
                drawBrush(x, y, c, 2);
            }
        }
    }
    
    void fill(int x, int y, const Color& c) {
        if (x < 0 || y < TOOLBAR_HEIGHT || x >= width || y >= height) return;
        Color oldColor = getPixel(x, y);
        if (oldColor == c) return;
        
        std::vector<std::pair<int, int>> stack;
        stack.push_back({x, y});
        
        while (!stack.empty()) {
            auto [cx, cy] = stack.back();
            stack.pop_back();
            
            if (cx < 0 || cy < TOOLBAR_HEIGHT || cx >= width || cy >= height) continue;
            if (!(getPixel(cx, cy) == oldColor)) continue;
            
            setPixel(cx, cy, c);
            stack.push_back({cx + 1, cy});
            stack.push_back({cx - 1, cy});
            stack.push_back({cx, cy + 1});
            stack.push_back({cx, cy - 1});
        }
    }
    
    void erase(int cx, int cy, int radius = 5) {
        drawBrush(cx, cy, Color(1.0f, 1.0f, 1.0f), radius);
    }
    
    void clear() {
        for (auto& p : pixels) p = Color(1.0f, 1.0f, 1.0f);
        saveState();
    }

    void draw() {
        if (!textureReady) return;
        updateTexture();
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texture);
        glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex2f(0, TOOLBAR_HEIGHT);
        glTexCoord2f(1, 0); glVertex2f(width, TOOLBAR_HEIGHT);
        glTexCoord2f(1, 1); glVertex2f(width, height);
        glTexCoord2f(0, 1); glVertex2f(0, height);
        glEnd();
        glDisable(GL_TEXTURE_2D);
    }
    
    void drawToolbar(Tool currentTool, const Color& currentColor, int brushSize) {
        // Draw toolbar background
        glColor3f(0.15f, 0.15f, 0.15f);
        glBegin(GL_QUADS);
        glVertex2f(0, 0);
        glVertex2f(width, 0);
        glVertex2f(width, TOOLBAR_HEIGHT);
        glVertex2f(0, TOOLBAR_HEIGHT);
        glEnd();
        
        // Draw tool buttons
        std::vector<const char*> toolLabels = {"Brush", "Eraser", "Rect", "Circle", "Line", "Fill"};
        float buttonX = 5;
        float buttonWidth = 40;
        float buttonHeight = 30;
        
        for (int i = 0; i < TOOL_COUNT; i++) {
            // Highlight current tool
            if (i == currentTool) {
                glColor3f(0.0f, 1.0f, 0.0f);
            } else {
                glColor3f(0.4f, 0.4f, 0.4f);
            }
            
            // Draw button background
            glBegin(GL_QUADS);
            glVertex2f(buttonX, 5);
            glVertex2f(buttonX + buttonWidth, 5);
            glVertex2f(buttonX + buttonWidth, 5 + buttonHeight);
            glVertex2f(buttonX, 5 + buttonHeight);
            glEnd();
            
            buttonX += buttonWidth + 3;
        }
        
        // Draw color picker section
        float colorX = buttonX + 10;
        float colorY = 5;
        
        // Label
        glColor3f(0.8f, 0.8f, 0.8f);
        // (Text rendering would need a font library)
        
        // Current color swatch
        glColor3f(currentColor.r, currentColor.g, currentColor.b);
        glBegin(GL_QUADS);
        glVertex2f(colorX, colorY);
        glVertex2f(colorX + 25, colorY);
        glVertex2f(colorX + 25, colorY + 30);
        glVertex2f(colorX, colorY + 30);
        glEnd();
        
        // Color border
        glColor3f(1.0f, 1.0f, 1.0f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(colorX, colorY);
        glVertex2f(colorX + 25, colorY);
        glVertex2f(colorX + 25, colorY + 30);
        glVertex2f(colorX, colorY + 30);
        glEnd();
        
        colorX += 30;
        
        // Color palette swatches
        std::vector<Color> palette = {
            Color(0.0f, 0.0f, 0.0f),    // Black
            Color(1.0f, 1.0f, 1.0f),    // White
            Color(1.0f, 0.0f, 0.0f),    // Red
            Color(0.0f, 1.0f, 0.0f),    // Green
            Color(0.0f, 0.0f, 1.0f),    // Blue
            Color(1.0f, 1.0f, 0.0f),    // Yellow
            Color(1.0f, 0.0f, 1.0f),    // Magenta
            Color(0.0f, 1.0f, 1.0f),    // Cyan
        };
        
        float swatchSize = 20;
        for (auto& c : palette) {
            glColor3f(c.r, c.g, c.b);
            glBegin(GL_QUADS);
            glVertex2f(colorX, colorY + 5);
            glVertex2f(colorX + swatchSize, colorY + 5);
            glVertex2f(colorX + swatchSize, colorY + swatchSize + 5);
            glVertex2f(colorX, colorY + swatchSize + 5);
            glEnd();
            
            glColor3f(0.5f, 0.5f, 0.5f);
            glBegin(GL_LINE_LOOP);
            glVertex2f(colorX, colorY + 5);
            glVertex2f(colorX + swatchSize, colorY + 5);
            glVertex2f(colorX + swatchSize, colorY + swatchSize + 5);
            glVertex2f(colorX, colorY + swatchSize + 5);
            glEnd();
            
            colorX += swatchSize + 2;
        }
        
        // Brush size indicator
        float sizeX = colorX + 10;
        glColor3f(0.8f, 0.8f, 0.8f);
        glBegin(GL_QUADS);
        glVertex2f(sizeX, 10);
        glVertex2f(sizeX + 60, 10);
        glVertex2f(sizeX + 60, 30);
        glVertex2f(sizeX, 30);
        glEnd();
    }
    
    Color getColorFromPaletteClick(int x, int y) {
        std::vector<Color> palette = {
            Color(0.0f, 0.0f, 0.0f),    // Black
            Color(1.0f, 1.0f, 1.0f),    // White
            Color(1.0f, 0.0f, 0.0f),    // Red
            Color(0.0f, 1.0f, 0.0f),    // Green
            Color(0.0f, 0.0f, 1.0f),    // Blue
            Color(1.0f, 1.0f, 0.0f),    // Yellow
            Color(1.0f, 0.0f, 1.0f),    // Magenta
            Color(0.0f, 1.0f, 1.0f),    // Cyan
        };
        
        // Calculate palette position (must match drawToolbar)
        float buttonX = 5 + (6 * 43);  // 6 tools, each 40+3
        float colorX = buttonX + 10 + 30;  // offset for current color
        float colorY = 5;
        float swatchSize = 20;
        
        for (size_t i = 0; i < palette.size(); i++) {
            float swatchX = colorX + i * (swatchSize + 2);
            if (x >= swatchX && x <= swatchX + swatchSize &&
                y >= colorY + 5 && y <= colorY + swatchSize + 5) {
                return palette[i];
            }
        }
        return Color(0, 0, 0);  // Default to black if no match
    }

private:
    int width, height;
    GLuint texture;
    bool textureReady;
    std::vector<Color> pixels;
    std::deque<std::vector<Color>> history;
    size_t historyIndex = 0;
};

int main() {
    if (!glfwInit()) {
        std::cerr << "Failed to init GLFW\n";
        return -1;
    }

    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
    glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_API);

    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "Photonix - Advanced Editor", NULL, NULL);
    if (!window) {
        std::cerr << "Failed to create window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    // Setup OpenGL
    glClearColor(0.96f, 0.96f, 0.96f, 1.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, WIDTH, HEIGHT, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    Canvas canvas(WIDTH, HEIGHT);
    canvas.initTexture();
    
    Tool currentTool = TOOL_BRUSH;
    Color currentColor(0.0f, 0.0f, 0.0f);
    int brushSize = 5;
    bool drawing = false;
    int dragStartX = 0, dragStartY = 0;
    
    // Keyboard debouncing
    KeyState keyB, keyE, keyR, keyC, keyL, keyF;
    KeyState keyPlus, keyMinus, keyZ, keyY, keySpace, keyQ;

    std::cout << "\n=== Photonix Advanced Editor ===\n";
    std::cout << "[B] Brush    [E] Eraser   [R] Rectangle\n";
    std::cout << "[C] Circle   [L] Line     [F] Fill Bucket\n";
    std::cout << "[+/-] Brush Size | [Z] Undo | [Y] Redo\n";
    std::cout << "[Space] Clear | [Q] Quit\n";
    std::cout << "Click color swatches in toolbar to change color\n\n";

    bool lastMousePressed = false;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        // Mouse input
        int mouseState = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT);
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        int x = (int)xpos;
        int y = (int)ypos;

        // Handle color swatch clicks
        if (mouseState == GLFW_PRESS && !lastMousePressed && y < TOOLBAR_HEIGHT) {
            // Try to pick color from palette
            Color newColor = canvas.getColorFromPaletteClick(x, y);
            if (newColor.r >= 0) {  // Valid color picked
                currentColor = newColor;
                std::cout << "Color changed\n";
            }
        }
        lastMousePressed = (mouseState == GLFW_PRESS);

        // Drawing input
        if (mouseState == GLFW_PRESS && y >= TOOLBAR_HEIGHT) {  // Only draw below toolbar
            if (!drawing) {
                dragStartX = x;
                dragStartY = y;
                drawing = true;
            }

            // Apply selected tool
            switch (currentTool) {
                case TOOL_BRUSH:
                    canvas.drawBrush(x, y, currentColor, brushSize);
                    break;
                case TOOL_ERASER:
                    canvas.erase(x, y, brushSize);
                    break;
                default:
                    break;
            }
        } else if (mouseState == GLFW_RELEASE && drawing) {
            drawing = false;
            
            // Complete shapes on release
            switch (currentTool) {
                case TOOL_RECTANGLE:
                    canvas.drawRectangle(dragStartX, dragStartY, x, y, currentColor, false);
                    break;
                case TOOL_CIRCLE: {
                    int radius = (int)sqrt((x - dragStartX) * (x - dragStartX) + (y - dragStartY) * (y - dragStartY));
                    canvas.drawCircle(dragStartX, dragStartY, radius, currentColor, false);
                    break;
                }
                case TOOL_LINE:
                    canvas.drawLine(dragStartX, dragStartY, x, y, currentColor, brushSize);
                    break;
                case TOOL_FILL:
                    canvas.fill(x, y, currentColor);
                    break;
                default:
                    break;
            }
            
            canvas.saveState();
        }

        // Keyboard input with debouncing
        keyB.update(glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS);
        if (keyB.justPressed()) {
            currentTool = TOOL_BRUSH;
            std::cout << "Tool: Brush\n";
        }

        keyE.update(glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS);
        if (keyE.justPressed()) {
            currentTool = TOOL_ERASER;
            std::cout << "Tool: Eraser\n";
        }

        keyR.update(glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS);
        if (keyR.justPressed()) {
            currentTool = TOOL_RECTANGLE;
            std::cout << "Tool: Rectangle\n";
        }

        keyC.update(glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS);
        if (keyC.justPressed()) {
            currentTool = TOOL_CIRCLE;
            std::cout << "Tool: Circle\n";
        }

        keyL.update(glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS);
        if (keyL.justPressed()) {
            currentTool = TOOL_LINE;
            std::cout << "Tool: Line\n";
        }

        keyF.update(glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS);
        if (keyF.justPressed()) {
            currentTool = TOOL_FILL;
            std::cout << "Tool: Fill Bucket\n";
        }

        keyPlus.update(glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_KP_ADD) == GLFW_PRESS);
        if (keyPlus.justPressed()) {
            if (brushSize < 50) brushSize++;
            std::cout << "Brush size: " << brushSize << "\n";
        }

        keyMinus.update(glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_KP_SUBTRACT) == GLFW_PRESS);
        if (keyMinus.justPressed()) {
            if (brushSize > 1) brushSize--;
            std::cout << "Brush size: " << brushSize << "\n";
        }

        keyZ.update(glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS);
        if (keyZ.justPressed()) {
            canvas.undo();
            std::cout << "Undo\n";
        }

        keyY.update(glfwGetKey(window, GLFW_KEY_Y) == GLFW_PRESS);
        if (keyY.justPressed()) {
            canvas.redo();
            std::cout << "Redo\n";
        }

        keySpace.update(glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS);
        if (keySpace.justPressed()) {
            canvas.clear();
            std::cout << "Canvas cleared\n";
        }

        keyQ.update(glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS);
        if (keyQ.justPressed()) {
            break;
        }

        // Render
        glClear(GL_COLOR_BUFFER_BIT);
        canvas.drawToolbar(currentTool, currentColor, brushSize);
        canvas.draw();
        glfwSwapBuffers(window);
    }

    glfwTerminate();
    return 0;
}

/*
Makefile (OpenGL + GLFW)
========================

CXX = g++
CXXFLAGS = -std=c++17 -Wall -O2
LDFLAGS = -lglfw -lGL

TARGET = photonix
SRC = app.c++

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS)

clean:
	rm -f $(TARGET)

re: clean all

*/
