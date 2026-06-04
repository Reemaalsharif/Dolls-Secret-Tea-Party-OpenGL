#define _CRT_SECURE_NO_WARNINGS
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl.h>
#include <GLUT/glut.h>
#else
#include <GL/glew.h>
#include <GL/freeglut.h>
#endif

#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <string>
#include <vector>
#include <sys/stat.h>

using namespace std;

// Global variables for texture IDs and animation states
GLuint roomTex = 0, girlTex = 0, doll1Tex = 0, doll2Tex = 0;

int scene = 1;                  // Current story scene index
float girlX = -0.65f;           // X-position of the girl character
float dollMoveX = 0.0f;         // Manual X-translation for dolls
float dollMoveY = 0.0f;         // Manual Y-translation for dolls
float scaleFactor = 1.0f;       // Zoom/Scale factor for objects
float rotationAngle = 0.0f;     // Manual rotation for objects

int sceneStartTime = 0;         // Timestamp when a scene starts (for animations)
float autoMoveY = 0.0f;         // Calculated vertical bobbing animation
float autoAngle = 0.0f;         // Calculated tilting animation

float d1_initX = -0.10f;        // Initial X position for Doll 1
float d2_initX = 0.20f;         // Initial X position for Doll 2
float dollsY = -0.62f;          // Common Y position for dolls

// Check if a file exists on the system
bool existsFile(string p) {
    struct stat buffer;
    return stat(p.c_str(), &buffer) == 0;
}

// Get the directory path of the source file to locate assets
string folderPath() {
    string p = __FILE__;
    int pos = (int)p.find_last_of("/\\");
    return p.substr(0, pos + 1);
}

// BMP Loader: Reads 24/32-bit BMPs and converts specific colors to transparent
GLuint LoadBMP(const char* filename, bool makeTransparent) {
    FILE* file = fopen(filename, "rb");
    if (!file) {
        cout << "Cannot open: " << filename << endl;
        return 0;
    }

    unsigned char header[54];
    fread(header, 1, 54, file);

    if (header[0] != 'B' || header[1] != 'M') {
        cout << "Not BMP file: " << filename << endl;
        fclose(file);
        return 0;
    }

    // Extracting image metadata from the BMP header
    int dataPos = header[10] | (header[11] << 8) | (header[12] << 16) | (header[13] << 24);
    int width = header[18] | (header[19] << 8) | (header[20] << 16) | (header[21] << 24);
    int height = header[22] | (header[23] << 8) | (header[24] << 16) | (header[25] << 24);
    short bpp = header[28] | (header[29] << 8);

    if (bpp != 24 && bpp != 32) {
        cout << "BMP must be 24-bit or 32-bit: " << filename << endl;
        fclose(file);
        return 0;
    }

    int bytes = bpp / 8;
    int rowSize = ((width * bytes + 3) / 4) * 4;

    unsigned char* data = new unsigned char[width * height * 4];
    unsigned char* row = new unsigned char[rowSize];

    fseek(file, dataPos, SEEK_SET);

    // Process pixel data and handle transparency (Chromakey)
    for (int y = 0; y < height; y++) {
        fread(row, 1, rowSize, file);

        for (int x = 0; x < width; x++) {
            int src = x * bytes;
            int dst = ((height - 1 - y) * width + x) * 4;

            unsigned char B = row[src];
            unsigned char G = row[src + 1];
            unsigned char R = row[src + 2];

            data[dst] = R;
            data[dst + 1] = G;
            data[dst + 2] = B;

            unsigned char A = 255;
            // If the pixel is nearly white, make it transparent
            if (makeTransparent && R > 215 && G > 215 && B > 215)
                A = 0;

            data[dst + 3] = A;
        }
    }

    delete[] row;
    fclose(file);

    // Generate OpenGL texture object
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0,
        GL_RGBA, GL_UNSIGNED_BYTE, data);

    delete[] data;

    cout << "Loaded: " << filename << endl;
    return tex;
}

// Helper to look for texture files in multiple possible paths
GLuint findTexture(vector<string> names, bool transparent) {
    string folder = folderPath();

    for (string name : names) {
        vector<string> paths = { folder + name, name };

        for (string p : paths) {
            if (existsFile(p))
                return LoadBMP(p.c_str(), transparent);
        }
    }

    cout << "Texture not found." << endl;
    return 0;
}

// Basic Shape Functions: Rectangles, Circles, and Ellipses
void rectShape(float x1, float y1, float x2, float y2) {
    glBegin(GL_QUADS);
    glVertex2f(x1, y1);
    glVertex2f(x2, y1);
    glVertex2f(x2, y2);
    glVertex2f(x1, y2);
    glEnd();
}

void circleShape(float x, float y, float r) {
    glBegin(GL_POLYGON);
    for (int i = 0; i < 60; i++) {
        float a = i * 2 * 3.14159f / 60;
        glVertex2f(x + r * cos(a), y + r * sin(a));
    }
    glEnd();
}

void ellipseShape(float x, float y, float rx, float ry) {
    glBegin(GL_POLYGON);
    for (int i = 0; i < 60; i++) {
        float a = i * 2 * 3.14159f / 60;
        glVertex2f(x + rx * cos(a), y + ry * sin(a));
    }
    glEnd();
}

// Procedural Drawing: Renders the "Lily" character using geometric primitives
void drawPixelLily(float x, float y, float s, float angle) {
    glPushMatrix();

    glTranslatef(x, y, 0);
    glRotatef(angle, 0, 0, 1);
    glScalef(s, s, 1);

    float px = 0.018f;

    // Drawing shadow
    glColor3f(0.20f, 0.18f, 0.18f);
    ellipseShape(0.0f, -0.36f, 0.15f, 0.025f);

    // Drawing Hair, Skin, Clothes, etc. using rectShape and glColor
    glColor3f(0.02f, 0.02f, 0.025f);
    rectShape(-6.5f * px, -11.0f * px, 6.5f * px, 16.0f * px);
    rectShape(-7.5f * px, -8.0f * px, -5.0f * px, 12.0f * px);
    rectShape(5.0f * px, -8.0f * px, 7.5f * px, 12.0f * px);

    glColor3f(0.035f, 0.035f, 0.040f);
    rectShape(-5.5f * px, 13.0f * px, 5.5f * px, 17.0f * px);
    rectShape(-6.5f * px, 10.0f * px, -3.0f * px, 14.0f * px);
    rectShape(3.0f * px, 10.0f * px, 6.5f * px, 14.0f * px);

    glColor3f(1.0f, 0.80f, 0.68f);
    rectShape(-4.2f * px, 3.5f * px, 4.2f * px, 12.0f * px);
    rectShape(-3.2f * px, 2.0f * px, 3.2f * px, 4.0f * px);

    glColor3f(0.015f, 0.015f, 0.020f);
    rectShape(-5.0f * px, 12.0f * px, 5.0f * px, 15.5f * px);
    rectShape(-4.5f * px, 10.0f * px, -1.0f * px, 13.5f * px);
    rectShape(1.0f * px, 10.0f * px, 4.5f * px, 13.5f * px);
    rectShape(-0.8f * px, 8.7f * px, 0.8f * px, 12.2f * px);

    rectShape(-6.5f * px, -6.0f * px, -4.2f * px, 9.0f * px);
    rectShape(4.2f * px, -6.0f * px, 6.5f * px, 9.0f * px);

    glColor3f(1.0f, 0.80f, 0.68f);
    rectShape(-1.4f * px, 0.5f * px, 1.4f * px, 2.5f * px);

    glColor3f(1.0f, 1.0f, 1.0f);
    rectShape(-4.0f * px, -3.0f * px, 4.0f * px, 1.0f * px);

    glColor3f(1.0f, 0.42f, 0.65f);
    rectShape(-4.2f * px, -10.0f * px, 4.2f * px, -3.0f * px);
    rectShape(-3.2f * px, -14.0f * px, -0.5f * px, -10.0f * px);
    rectShape(0.5f * px, -14.0f * px, 3.2f * px, -10.0f * px);

    glColor3f(0.78f, 0.13f, 0.40f);
    rectShape(-3.5f * px, -3.0f * px, -2.5f * px, 1.0f * px);
    rectShape(2.5f * px, -3.0f * px, 3.5f * px, 1.0f * px);
    rectShape(-4.2f * px, -4.0f * px, 4.2f * px, -3.0f * px);

    glColor3f(1.0f, 0.80f, 0.68f);
    rectShape(-6.0f * px, -8.0f * px, -4.2f * px, -1.0f * px);
    rectShape(4.2f * px, -8.0f * px, 6.0f * px, -1.0f * px);

    rectShape(-3.0f * px, -18.0f * px, -1.0f * px, -14.0f * px);
    rectShape(1.0f * px, -18.0f * px, 3.0f * px, -14.0f * px);

    glColor3f(1, 1, 1);
    rectShape(-3.0f * px, -20.0f * px, -1.0f * px, -18.0f * px);
    rectShape(1.0f * px, -20.0f * px, 3.0f * px, -18.0f * px);

    glColor3f(0.04f, 0.05f, 0.12f);
    rectShape(-4.0f * px, -22.0f * px, -1.0f * px, -20.0f * px);
    rectShape(1.0f * px, -22.0f * px, 4.0f * px, -20.0f * px);

    glColor3f(0.02f, 0.02f, 0.03f);
    rectShape(-3.3f * px, 7.0f * px, -1.6f * px, 9.6f * px);
    rectShape(1.6f * px, 7.0f * px, 3.3f * px, 9.6f * px);

    glColor3f(1, 1, 1);
    rectShape(-2.8f * px, 8.5f * px, -2.3f * px, 9.2f * px);
    rectShape(2.3f * px, 8.5f * px, 2.8f * px, 9.2f * px);

    glColor3f(1.0f, 0.55f, 0.62f);
    rectShape(-4.0f * px, 5.0f * px, -3.0f * px, 6.0f * px);
    rectShape(3.0f * px, 5.0f * px, 4.0f * px, 6.0f * px);

    glColor3f(0.30f, 0.08f, 0.10f);
    rectShape(-0.8f * px, 4.2f * px, 0.8f * px, 4.8f * px);

    glColor3f(1.0f, 0.35f, 0.60f);
    rectShape(-6.0f * px, 11.6f * px, -5.0f * px, 12.7f * px);
    rectShape(-4.7f * px, 11.2f * px, -3.4f * px, 13.0f * px);
    rectShape(-5.0f * px, 10.8f * px, -4.4f * px, 13.3f * px);

    glPopMatrix();
}

// Function to draw a cup with a handle
void drawCup(float x, float y, float r) {
    glColor3f(0.9f, 0.9f, 0.9f);
    glBegin(GL_LINE_STRIP); // Draw handle
    for (int i = 0; i < 40; i++) {
        float a = i * 3.14159f / 20;
        glVertex2f(x + r + 0.012f * cos(a), y + 0.012f * sin(a));
    }
    glEnd();

    glColor3f(1.0f, 1.0f, 1.0f); // Cup outer
    circleShape(x, y, r);

    glColor3f(0.4f, 0.2f, 0.1f); // Liquid (tea/coffee)
    circleShape(x, y, r * 0.7f);
}

// Function to draw a cookie/biscuit with chocolate chips
void drawBiscuit(float x, float y) {
    glColor3f(0.82f, 0.61f, 0.35f);
    circleShape(x, y, 0.018f);

    glColor3f(0.2f, 0.1f, 0.0f);
    glPointSize(2.0f);
    glBegin(GL_POINTS); // Chocolate chips
    glVertex2f(x, y);
    glVertex2f(x + 0.006f, y + 0.006f);
    glVertex2f(x - 0.006f, y - 0.006f);
    glEnd();
}

void drawTableAndCookies() {
    float tableX = 0.05f;
    float tableY = -0.70f;

    glColor3f(0.7f, 0.5f, 0.3f);
    ellipseShape(tableX, tableY, 0.30f, 0.11f);

    drawBiscuit(tableX - 0.02f, tableY + 0.01f);
    drawBiscuit(tableX + 0.04f, tableY - 0.02f);
}

void drawCups(float x1, float y1, float x2, float y2) {
    drawCup(x1, y1, 0.022f);
    drawCup(x2, y2, 0.022f);
}

// Generic texture renderer: Draws a textured quad with rotation and flipping
void drawImage(float x, float y, float w, float h, GLuint tex, bool flip, float angle = 0.0f) {
    if (tex == 0) return;

    glPushMatrix();

    glTranslatef(x + w / 2, y + h / 2, 0);
    glRotatef(angle, 0, 0, 1);
    glTranslatef(-(w / 2), -(h / 2), 0);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, tex);

    glColor3f(1, 1, 1);

    glBegin(GL_QUADS);
    if (!flip) {
        glTexCoord2f(0, 0); glVertex2f(0, 0);
        glTexCoord2f(1, 0); glVertex2f(w, 0);
        glTexCoord2f(1, 1); glVertex2f(w, h);
        glTexCoord2f(0, 1); glVertex2f(0, h);
    }
    else {
        glTexCoord2f(0, 1); glVertex2f(0, 0);
        glTexCoord2f(1, 1); glVertex2f(w, 0);
        glTexCoord2f(1, 0); glVertex2f(w, h);
        glTexCoord2f(0, 0); glVertex2f(0, h);
    }
    glEnd();

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);

    glPopMatrix();
}

// Narrative box at the bottom of the screen
void narrator(string line1, string line2 = "") {
    glColor3f(0.98f, 0.92f, 0.84f);
    rectShape(-0.98f, -0.98f, 0.98f, -0.75f);

    glColor3f(0.4f, 0.2f, 0.1f);
    glLineWidth(3);
    glBegin(GL_LINE_LOOP);
    glVertex2f(-0.98f, -0.98f);
    glVertex2f(0.98f, -0.98f);
    glVertex2f(0.98f, -0.75f);
    glVertex2f(-0.98f, -0.75f);
    glEnd();

    glColor3f(0.1f, 0.05f, 0.0f);
    glRasterPos2f(-0.92f, -0.84f);
    for (char c : line1)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);

    if (line2 != "") {
        glRasterPos2f(-0.92f, -0.92f);
        for (char c : line2)
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
    }
}

// Text bubble for character dialogue
void bubble(float x, float y, string s) {
    float width = s.length() * 0.026f;

    glColor3f(1, 1, 1);
    rectShape(x, y, x + width, y + 0.12f);

    glColor3f(0, 0, 0);
    glLineWidth(1.5);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y);
    glVertex2f(x + width, y);
    glVertex2f(x + width, y + 0.12f);
    glVertex2f(x, y + 0.12f);
    glEnd();

    glRasterPos2f(x + 0.02f, y + 0.05f);
    for (char c : s)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, c);
}

// Main logic for drawing the scene based on the story stage
void drawScene() {
    // 1. Draw Background
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, roomTex);
    glColor3f(1, 1, 1);

    glBegin(GL_QUADS);
    glTexCoord2f(0, 1); glVertex2f(-1, -1);
    glTexCoord2f(1, 1); glVertex2f(1, -1);
    glTexCoord2f(1, 0); glVertex2f(1, 1);
    glTexCoord2f(0, 0); glVertex2f(-1, 1);
    glEnd();

    glDisable(GL_TEXTURE_2D);

    // 2. Automated Animation Calculation (Bobbing and Tilting)
    int elapsed = glutGet(GLUT_ELAPSED_TIME) - sceneStartTime;
    if (elapsed < 4500) {
        float t = elapsed / 1000.0f;
        autoMoveY = 0.020f * sin(t * 5.0f);
        autoAngle = 8.0f * sin(t * 5.0f);
    }
    else {
        autoMoveY = 0.0f;
        autoAngle = 0.0f;
    }

    float tableX = 0.05f;
    float tableY = -0.70f;

    float d1x = d1_initX + dollMoveX;
    float d2x = d2_initX + dollMoveX;
    float dy = dollsY + dollMoveY + autoMoveY;

    float dollW = 0.18f * scaleFactor;
    float dollH = 0.27f * scaleFactor;

    // 3. Render Dolls and Lily based on the scene index
    drawImage(d1x - dollW / 2, dy - 0.05f, dollW, dollH, doll1Tex, true, rotationAngle + autoAngle);
    drawImage(d2x - dollW / 2, dy - 0.05f, dollW, dollH, doll2Tex, true, rotationAngle - autoAngle);

    float lilyScale = 0.95f * scaleFactor;

    if (scene == 1 || scene == 6) {
        drawPixelLily(-0.65f, -0.45f, lilyScale, rotationAngle);
    }
    else if (scene == 2 || scene == 5) {
        drawPixelLily(girlX, -0.45f, lilyScale, rotationAngle);
    }

    drawTableAndCookies();

    // 4. Scene-specific narrative and dialogue bubbles
    if (scene == 1) {
        drawCups(tableX - 0.12f, tableY, tableX + 0.10f, tableY);
        narrator("Lily was playing with her favorite dolls, Rose and Daisy.", "They were having a lovely afternoon tea party together.");
        bubble(-0.65f, 0.45f, "Would you like some more tea, Rose?");
    }
    else if (scene == 2) {
        drawCups(tableX - 0.12f, tableY, tableX + 0.10f, tableY);
        narrator("Suddenly, Lily's mom called her for dinner.", "She had to leave quickly, leaving her dolls alone.");
        bubble(girlX + 0.1f, 0.45f, "I'll be back soon! Stay here.");
    }
    else if (scene == 3) {
        drawCups(d1x + 0.08f, dy + 0.08f, d2x - 0.08f, dy + 0.08f);
        narrator("As soon as Lily left, the room became magical.", "The dolls came to life and started their own party!");
        bubble(d1x - 0.15f, 0.5f, "Whew! I thought she'd never leave.");
        bubble(d2x + 0.05f, 0.45f, "Pass me a cookie, Daisy!");
    }
    else if (scene == 4) {
        drawCups(d1x + 0.08f, dy + 0.08f, d2x - 0.08f, dy + 0.08f);
        narrator("They laughed and danced, enjoying the delicious treats.", "It was a secret world that no human had ever seen.");
        bubble(-0.2f, 0.55f, "This is the best party ever!");
    }
    else if (scene == 5) {
        drawCups(d1x + 0.08f, dy + 0.08f, d2x - 0.08f, dy + 0.08f);
        narrator("Wait! Lily is coming back! She forgot her book!", "The dolls had to freeze and return to their places instantly.");
        bubble(-0.1f, 0.6f, "QUICK! SHE'S COMING!");
    }
    else if (scene == 6) {
        drawCups(tableX - 0.18f, tableY + 0.02f, tableX + 0.16f, tableY - 0.01f);
        narrator("Everything looked normal, but the cups were not where she left them.", "Lily wondered... do dolls really come to life at night?");
        bubble(-0.75f, 0.45f, "Hmm... that's very strange.");
    }
}

// Display callback: Clears buffer and redraws everything
void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    drawScene();
    glutSwapBuffers();
}

// Timer: Updates at ~33 FPS
void timer(int value) {
    glutPostRedisplay();
    glutTimerFunc(30, timer, 0);
}

// Keyboard input handling
void key(unsigned char k, int x, int y) {
    if (k == 'n' || k == 'N') { // Next scene
        if (scene < 6) scene++;
        sceneStartTime = glutGet(GLUT_ELAPSED_TIME);
    }

    if (k == 'p' || k == 'P') { // Previous scene
        if (scene > 1) scene--;
        sceneStartTime = glutGet(GLUT_ELAPSED_TIME);
    }

    if (k == 'g' || k == 'G') { // Move Lily
        girlX += 0.1f;
        if (girlX > 1) girlX = -1;
    }

    if (k == 'r' || k == 'R') { // Reset everything
        scene = 1;
        girlX = -0.65f;
        dollMoveX = 0;
        dollMoveY = 0;
        scaleFactor = 1.0f;
        rotationAngle = 0.0f;
        sceneStartTime = glutGet(GLUT_ELAPSED_TIME);
    }

    if (k == '+' || k == '=') // Zoom In
        scaleFactor += 0.1f;

    if (k == '-' || k == '_') // Zoom Out
        if (scaleFactor > 0.2f) scaleFactor -= 0.1f;

    if (k == 'l' || k == 'L') // Rotate Clockwise
        rotationAngle += 5.0f;

    if (k == 'z' || k == 'Z') // Rotate Counter-Clockwise
        rotationAngle -= 5.0f;

    if (k == 27) // ESC key to exit
        exit(0);

    glutPostRedisplay();
}

// Special keys (Arrows) to move the dolls manually
void special(int k, int x, int y) {
    if (k == GLUT_KEY_LEFT) dollMoveX -= 0.05f;
    if (k == GLUT_KEY_RIGHT) dollMoveX += 0.05f;
    if (k == GLUT_KEY_UP) dollMoveY += 0.05f;
    if (k == GLUT_KEY_DOWN) dollMoveY -= 0.05f;

    glutPostRedisplay();
}

// Initial OpenGL setup and texture loading
void init() {
    glClearColor(1, 1, 1, 1);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-1, 1, -1, 1); // Set coordinate system to -1 to 1

    roomTex = findTexture({ "room.bmp" }, false);
    girlTex = findTexture({ "girl.bmp", "character_3.bmp" }, true);
    doll1Tex = findTexture({ "doll1.bmp", "character_2.bmp" }, true);
    doll2Tex = findTexture({ "doll2.bmp", "character_1.bmp" }, true);

    sceneStartTime = glutGet(GLUT_ELAPSED_TIME);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutInitWindowSize(900, 650);
    glutCreateWindow("Doll's Secret Tea Party");

    init();

    glutDisplayFunc(display);
    glutKeyboardFunc(key);
    glutSpecialFunc(special);
    glutTimerFunc(30, timer, 0);

    glutMainLoop();
    return 0;
}
