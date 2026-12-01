#include"VAO.h"

// Constructor that generates a VAO ID
VAO::VAO()
{
	glGenVertexArrays(1, &ID);
}

// Links a VBO to the VAO using a certain layout

void VAO::LinkVBO(VBO& VBO, GLuint layout, GLuint count,
                  GLuint type, GLsizeiptr stride, void* offest)
{
    this->Bind();

    VBO.Bind();

    glVertexAttribPointer(
        layout,
        count,
        type,
        GL_FALSE,
        stride,
        offest
    );

    glEnableVertexAttribArray(layout);

    VBO.Unbind();

    this->Unbind();
}


// Binds the VAO
void VAO::Bind()
{
	glBindVertexArray(ID);
}

// Unbinds the VAO
void VAO::Unbind()
{
	glBindVertexArray(0);
}

// Deletes the VAO
void VAO::Delete()
{
    if (ID != 0) {
        glDeleteVertexArrays(1, &ID);
        ID = 0;
    }
}