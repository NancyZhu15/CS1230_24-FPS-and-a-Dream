#include "textures.h"
#include <QImage>
#include <stdexcept>
#include <string>

//load images and upload them in to the GPU
void CityTextures::initialize() {

    const char *names[] = {"brick_color", "pavement_color", "sign_color", "brick_normal", "pavement_normal", "flat_normal","sign_vertical"};

    glGenTextures(int(m_ids.size()),m_ids.data()); //Creates six texture names and stores them in m_ids.
    glPixelStorei(GL_UNPACK_ALIGNMENT,1); // ONE BITE

    //loop over the images :D
    for (size_t i = 0; i < m_ids.size(); i++) {

        std::string path = std::string(":/resources/textures/") + names[i] + ".png";
        QImage image(QString::fromStdString(path));
        if (image.isNull()) throw std::runtime_error("could not load texture: " + path);

        // opengl uv coordinates start at the bottom of the image
        image = image.convertToFormat(QImage::Format_RGBA8888).mirrored();

        glBindTexture(GL_TEXTURE_2D,m_ids[i]);
        //copies the actual image pixels to OpenGL’s texture storage
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,image.width(),image.height(), 0, GL_RGBA,GL_UNSIGNED_BYTE,image.constBits());
        //wrap and repeat
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
        //FILTERING
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        //mipmap
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    glBindTexture(GL_TEXTURE_2D,0);
    glPixelStorei(GL_UNPACK_ALIGNMENT,4);
}

//Select textures before drawing an object
void CityTextures::bind(int surface, bool flatNormal) const {

    // 0 : brick
    // 1 : pavement
    // 2 : sign
    // 3 : brick normal
    // 4 : Pavement
    // 5 : normal
    int color = surface >= 1 && surface <= 3 ? surface-1 : 0;

    // surface 4 uses the tall advertisement
    if (surface == 4) {
        color = 6;
    }
    int normal = flatNormal ? 5 : (surface == 2 ? 4 : 3);

    glActiveTexture(GL_TEXTURE0); //texture 0
    glBindTexture(GL_TEXTURE_2D,m_ids[color]);

    glActiveTexture(GL_TEXTURE1); // texture 1 normal
    glBindTexture(GL_TEXTURE_2D,m_ids[normal]);
    glActiveTexture(GL_TEXTURE0);
}

// delete the GPU textures- bye bye
void CityTextures::destroy() {

    glDeleteTextures(int(m_ids.size()),m_ids.data()); // kills the textures
    m_ids.fill(0); //zero zero zero
}
