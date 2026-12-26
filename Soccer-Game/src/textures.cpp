// ---------------------------------------------------------------
// textures.cpp - loading the grass, flags and ball images.
// Uses stb_image.h, the same image loader that was used in the
// texture lab (Lab 7), and the same OpenGL texture calls.
// ---------------------------------------------------------------

#define STB_IMAGE_IMPLEMENTATION
#include <iostream>
#include <GL/glut.h>
#include "../include/stb_image.h"

const int FLAG_COUNT = 2;

bool loadAllTextures();
GLuint grassTexture();
GLuint flagTexture(int index);
GLuint ballTexture();

static GLuint grassTextureID = 0;
static GLuint flagTextureIDs[FLAG_COUNT] = { 0 };
static GLuint ballTextureID = 0;

// The files are looked up relative to the project folder, so the
// program must be started from the folder that contains Flags/ and
// Textures/ (see README).
static const char* FLAG_FILES[FLAG_COUNT] = {
    "assets/Flags/flag1.png",
    "assets/Flags/flag2.png"
};

static const char* GRASS_FILE = "assets/Textures/grass.png";
static const char* BALL_FILE  = "assets/Textures/ball.png";

// Loads one image file and turns it into an OpenGL texture.
// This is the loadTexture() function from the texture lab.
static GLuint loadTexture(const char* filename)
{
    int width = 0;
    int height = 0;
    int channels = 0;

    unsigned char* data = stbi_load(filename, &width, &height, &channels, 3);

    if (data == NULL)
    {
        std::cout << "Could not load texture: " << filename << std::endl;
        return 0;
    }

    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, data);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(data);

    return textureID;
}

// Loads the grass texture and every flag once, at start-up.
bool loadAllTextures()
{
    bool everythingLoaded = true;

    grassTextureID = loadTexture(GRASS_FILE);
    if (grassTextureID == 0)
        everythingLoaded = false;

    for (int i = 0; i < FLAG_COUNT; i++)
    {
        flagTextureIDs[i] = loadTexture(FLAG_FILES[i]);
        if (flagTextureIDs[i] == 0)
            everythingLoaded = false;
    }

    ballTextureID = loadTexture(BALL_FILE);
    if (ballTextureID == 0)
        everythingLoaded = false;

    return everythingLoaded;
}

GLuint grassTexture()
{
    return grassTextureID;
}

GLuint flagTexture(int index)
{
    if (index < 0 || index >= FLAG_COUNT)
        return 0;
    return flagTextureIDs[index];
}

GLuint ballTexture()
{
    return ballTextureID;
}

