#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif
#include <cmath>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <fstream>

struct Vec3 {
    float x, y, z;
    
    Vec3(float _x = 0, float _y = 0, float _z = 0) : x(_x), y(_y), z(_z) {}

    Vec3 operator+(const Vec3& v) const { return Vec3(x + v.x, y + v.y, z + v.z); }
    void operator+=(const Vec3& v) { x += v.x; y += v.y; z += v.z; }
    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }
};

struct Particle {
    Vec3 pos;       
    Vec3 vel;       
    Vec3 color;     
    float life;     
    float fadeSpeed; 
    float size;     
};

std::vector<Particle> particles;
std::vector<Particle> particles2;
const int MAX_PARTICLES = 1000;
GLuint textureID;
GLuint textureID2;
int lastTime = 0;

Vec3 gravity(0.0f, -1.5f, 0.0f);

GLuint loadBMP_custom(const char* imagepath) {
    unsigned char header[54];
    unsigned int dataPos;
    unsigned int width, height; 
    unsigned int imageSize;
    unsigned char* data;

    FILE* file = fopen(imagepath, "rb");
    if (!file) {
        return 0;
    }

    if (fread(header, 1, 54, file) != 54 || header[0] != 'B' || header[1] != 'M') {
        fclose(file);
        return 0;
    }

    dataPos   = *(int*)&(header[0x0A]);
    imageSize = *(int*)&(header[0x22]);
    width     = *(int*)&(header[0x12]);
    height    = *(int*)&(header[0x16]);

    if (imageSize == 0) imageSize = width * height * 3;
    if (dataPos == 0) dataPos = 54;

    data = new unsigned char[imageSize];
    fread(data, 1, imageSize, file);
    fclose(file);

    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_BGR_EXT, GL_UNSIGNED_BYTE, data);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    
    delete[] data;
    return textureID;
}

float randomFloat(float min, float max) {
    return min + static_cast<float>(rand()) / (static_cast<float>(RAND_MAX / (max - min)));
}

void respawnParticle(Particle& p) {
    p.pos = Vec3(randomFloat(-10, 10), 10, randomFloat(-10, 10));
    
    float angle = randomFloat(0, 6.28f);
    
    p.vel.x = cos(angle) * randomFloat(1.0f, 3.0f);
    p.vel.y = randomFloat(-1.0f, -2.0f); 
    p.vel.z = sin(angle) * randomFloat(0.5f, 1.5f);

    p.color = Vec3(1.0f, 1.0f, 1.0f); 
    p.life = 1.0f;
    p.fadeSpeed = randomFloat(0.3f, 0.5f);
    p.size = randomFloat(0.2f, 0.8f);
}

void respawnParticle2(Particle& p) {
    p.pos = Vec3(randomFloat(-1.0f, 1.0f), 0.0f, randomFloat(-1.0f, 1.0f));
    
    float angle = randomFloat(0, 6.28f);
    p.vel.x = cos(angle) * randomFloat(0.5f, 1.5f);
    p.vel.y = randomFloat(2.0f, 4.0f);
    p.vel.z = sin(angle) * randomFloat(0.5f, 1.5f);

    p.color = Vec3(0.5f, 0.5f, 0.5f); 
    p.life = 1.0f;
    p.fadeSpeed = randomFloat(0.5f, 1.0f);
    p.size = randomFloat(0.5f, 1.5f);
}

void initParticles() {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle p;
        respawnParticle(p);
        p.life = 1.0f;
        particles.push_back(p);
    }

    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle p;
        respawnParticle2(p);
        p.life = 1.0f;
        particles2.push_back(p);
    }
}

void update(float dt) {
    Vec3 startColor(1.0f, 1.0f, 1.0f);
    Vec3 midColor(0.0f, 1.0f, 0.0f);
    Vec3 endColor(1.0f, 0.0f, 0.0f);

    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle& p = particles[i];

        if (p.life > 0.0f) {
            p.vel += gravity * dt;
            p.pos += p.vel * dt;   
            p.life -= p.fadeSpeed * dt;

            if (p.life > 0.5f) {
                float t = (1.0f - p.life) * 2.0f; 
                p.color.x = startColor.x + (midColor.x - startColor.x) * t;
                p.color.y = startColor.y + (midColor.y - startColor.y) * t;
                p.color.z = startColor.z + (midColor.z - startColor.z) * t;
            } else {
                float t = (0.5f - p.life) * 2.0f;
                p.color.x = midColor.x + (endColor.x - midColor.x) * t;
                p.color.y = midColor.y + (endColor.y - midColor.y) * t;
                p.color.z = midColor.z + (endColor.z - midColor.z) * t;
            }
        } else {
            respawnParticle(p);
        }
    }

    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle& p = particles2[i];

        if (p.life > 0.0f) {
            p.pos += p.vel * dt;   
            p.life -= p.fadeSpeed * dt;
            p.size *= 1.01f;
        } else {
            respawnParticle2(p);
        }
    }
}

void draw() {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    glEnable(GL_TEXTURE_2D);

    float modelview[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, modelview);

    Vec3 right(modelview[0], modelview[4], modelview[8]);
    Vec3 up(modelview[1], modelview[5], modelview[9]);

    glBindTexture(GL_TEXTURE_2D, textureID);
    glBegin(GL_QUADS);
    for (const auto& p : particles) {
        if (p.life <= 0.0f) continue;

        glColor4f(p.color.x, p.color.y, p.color.z, p.life);

        Vec3 v1 = p.pos + (right * -p.size) + (up * -p.size);
        Vec3 v2 = p.pos + (right * p.size) + (up * -p.size);
        Vec3 v3 = p.pos + (right * p.size) + (up * p.size);
        Vec3 v4 = p.pos + (right * -p.size) + (up * p.size);

        glTexCoord2f(0.0f, 0.0f); glVertex3f(v1.x, v1.y, v1.z);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(v2.x, v2.y, v2.z);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(v3.x, v3.y, v3.z);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(v4.x, v4.y, v4.z);
    }
    glEnd();

    glBindTexture(GL_TEXTURE_2D, textureID2);
    glBegin(GL_QUADS);
    for (const auto& p : particles2) {
        if (p.life <= 0.0f) continue;

        glColor4f(p.color.x, p.color.y, p.color.z, p.life);
        
        Vec3 v1 = p.pos + (right * -p.size) + (up * -p.size);
        Vec3 v2 = p.pos + (right * p.size) + (up * -p.size);
        Vec3 v3 = p.pos + (right * p.size) + (up * p.size);
        Vec3 v4 = p.pos + (right * -p.size) + (up * p.size);

        glTexCoord2f(0.0f, 0.0f); glVertex3f(v1.x, v1.y, v1.z);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(v2.x, v2.y, v2.z);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(v3.x, v3.y, v3.z);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(v4.x, v4.y, v4.z);
    }
    glEnd();

    glDisable(GL_TEXTURE_2D);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    
    gluLookAt(0.0, 5.0, 15.0,
              0.0, 5.0, 0.0,
              0.0, 1.0, 0.0);

    draw();
    
    glutSwapBuffers();
}

void idle() {
    int time = glutGet(GLUT_ELAPSED_TIME);
    float dt = (time - lastTime) / 1000.0f;
    lastTime = time;

    update(dt);
    glutPostRedisplay();
}

void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (double)w / (double)h, 1.0, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Vjezba 2 - Sustav Cestica");

    glEnable(GL_DEPTH_TEST);
    srand(time(0));

    textureID = loadBMP_custom("snow.bmp");
    textureID2 = loadBMP_custom("explosion.bmp");

    initParticles();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutIdleFunc(idle);

    glutMainLoop();
    return 0;
}