#include "monument.h"
#include "geometry.h"
#include "platform.h"
#include <GL/freeglut.h>
#include <cmath>

//draw a wing of the sriti shoudho
//apexz and wingz are the forward backward wing shape tip and wing terminuses
void drawwing(float basey,float height, float halfspan, float apexz, float wingz, float colorbw,bool isFirstWing){
    float thickness = 0.35f;
    float insidespan = 0.7;
    float innerheight = height * 0.2f;
    float innerZ = apexz+(wingz-apexz)*(insidespan/halfspan);

    //run wing loop twice once for each half mirrored
    for(int side=-1; side<=1; side+=2){
        float s=(float)side;
        //front face of the wing
        glColor3f(colorbw*0.85f,colorbw*0.85f,colorbw*0.85f);
        /*glBegin(GL_QUADS);
            glNormal3f(s*0.25f,0.15f,0.95f);
            glVertex3f(0.0f, basey+height,apexz+thickness*0.5f);//top peak a
            glVertex3f(s*halfoutsidespan, basey,wingz+thickness*0.5f);//outer corner b
            glVertex3f(s*insidespan, basey,innerZ+thickness*0.5f);//archway base c ie. the inner corner
            glVertex3f(0.0f, basey+innerheight,apexz+thickness*0.5f);//arch way peak d the inner peak
        glEnd();*/
        glBegin(GL_TRIANGLES);
            glNormal3f(-s * 0.25f, 0.15f, 0.95f);
            glVertex3f(0.0f, basey, apexz+thickness*0.5f);
            glVertex3f(0.0f, height+basey, apexz+thickness*0.5f);
            glVertex3f(s*halfspan, basey , wingz+thickness*0.5f);
        glEnd();
        //back face of the wing same as front but with minuses for thickness
        //color needs to be slightly darker
        glColor3f(colorbw,colorbw,colorbw);
        /*glBegin(GL_QUADS);
            glNormal3f(-s*0.25f,-0.15f,-0.95f);
            glVertex3f(0.0f, basey+innerheight,apexz-thickness*0.5f);//arch way peak d the inner peak
            glVertex3f(s*insidespan, basey,innerZ-thickness*0.5f);//archway base c ie. the inner corner
            glVertex3f(s*halfoutsidespan, basey,wingz-thickness*0.5f);//outer corner b
            glVertex3f(0.0f, basey+height,apexz-thickness*0.5f);//top peak a
        glEnd();//for some reason the model is wierd unless i reverse the order
        */
        glBegin(GL_TRIANGLES);
            glNormal3f(s * 0.25f, -0.15f, -0.95f);
            glVertex3f(s*halfspan, basey , wingz-thickness*0.5f);
            glVertex3f(0.0f, height+basey, apexz-thickness*0.5f);
            glVertex3f(0.0f, basey, apexz-thickness*0.5f);
        glEnd();
        //top rim 
        //color need to be slightly lighter
         glColor3f(colorbw*1.15f,colorbw*1.15f,colorbw*1.15f);
         glBegin(GL_QUADS);
            glNormal3f(s*0.7f,0.7f,0.0f);
            glVertex3f(0.0f, basey+height,apexz+thickness*0.5f);//top peak a fron
            glVertex3f(0.0f, basey+height,apexz-thickness*0.5f);//top peak a back
            glVertex3f(s*halfspan, basey,wingz-thickness*0.5f);//outer corner b back
            glVertex3f(s*halfspan, basey,wingz+thickness*0.5f);//outer corner b fornt
            
        glEnd();

        //the fornt triangle
        //front bar and the diamond 
        // Only draw the sloped triangle and horizontal bar on the first wing (i == 0)55
    if (isFirstWing) {
        // 1. Single sloped brick-colored triangle in front of the outer wing
        float triTopY  = basey + innerheight * 1.15f;        // Top peak Y
        float triTopZ  = apexz + thickness * 0.55f;          // Top peak Z (against the wing)
        float triBaseY = basey;                              // Bottom corners sit on platform
        float triBaseZ = wingz + thickness * 0.55f;          // Bottom edge wingz 
        float triSpanX = halfspan;                         // Half-width of triangle base

        // Brick red color (matching the platform)
        glColor3f(0.76f, 0.28f, 0.22f);

        glBegin(GL_TRIANGLES);
            // Automatically calculate and set the normal for this sloped triangle
            setTriangleNormal(
                 0.0f,      triTopY,  triTopZ,   // Top peak
                -triSpanX,  triBaseY, triBaseZ,  // Bottom-left corner
                 triSpanX,  triBaseY, triBaseZ   // Bottom-right corner
            );

            glVertex3f( 0.0f,     triTopY,  triTopZ);  // Top peak
            glVertex3f(-triSpanX, triBaseY, triBaseZ); // Bottom-left corner
            glVertex3f( triSpanX, triBaseY, triBaseZ); // Bottom-right corner
        glEnd();

        // 2. Horizontal bar about a third of the way up the front wing
        float barRatio = 0.33f; // 1/3 up the wing
        float barY = basey + height * barRatio;
        float spanAtBar = halfspan * (1.0f - barRatio);
        float zAtBar = apexz + (wingz - apexz) * (1.0f - barRatio);

        drawbox(0.0f, barY - 0.12f, zAtBar, spanAtBar * 2.0f, 0.24f, thickness * 1.1f,
                colorbw * 0.75f, colorbw * 0.75f, colorbw * 0.75f);
    }
    }
    
}

void drawallwings(){
    drawplatform();
    //void drawwing(float basey,float height, float halfoutsidespan, float apexz, float wingz, float colorbw)
    float platformheight=1.20f;
    for (int i=0;i<7;i++){
        float norm=i/6.0f;

        float height=15.0f+(3.5f-15.0f)*pow(norm,0.82f);//shrinks the height in a curve/exponentially
        float halfoutsidespan=2.5f+(14.5f-2.5f)*norm;//expands the wing linearly
        float wingz=6.0f-i*0.15f;
        float apexz=3.8f-i*1.65f;
        float color=0.75f-i*0.03f;//float color=0.9f-i*0.03f;
        drawwing(platformheight,height,halfoutsidespan,apexz,wingz,color,(i == 0));
    }
}
