#include <cstdlib>
#include <initializer_list>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include "app/src/main/cpp/EyeTriangle.h"
#include <GLES2/gl2ext.h>
#include "shaders.h"
GLuint shader(GLenum type,const char *src) {
  auto shader=glCreateShader(type); glShaderSource(shader,1,&src,nullptr);glCompileShader(shader);
  GLint ok;glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);assert(ok);return shader;
}
int main(){
  auto d=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(eglInitialize(d,nullptr,nullptr));
  const EGLint attr[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
  EGLConfig cfg; EGLint count;
  assert(eglChooseConfig(d,attr,&cfg,1,&count)&&count==1);
  constexpr int W=99,H=101;
  const EGLint dim[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE},ver[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
  auto surf=eglCreatePbufferSurface(d,cfg,dim);auto ctx=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ver);
  assert(eglMakeCurrent(d,surf,surf,ctx));
  printf("%s\n",glGetString(GL_RENDERER));
  auto program=glCreateProgram();glAttachShader(program,shader(GL_VERTEX_SHADER,sVertexShader));glAttachShader(program,shader(GL_FRAGMENT_SHADER,sFragmentShader));glLinkProgram(program);
  GLint ok;glGetProgramiv(program,GL_LINK_STATUS,&ok);assert(ok);glUseProgram(program);
  auto position=glGetAttribLocation(program,"a_position"),uv=glGetAttribLocation(program,"a_uv");
  GLuint t[2];glGenTextures(2,t);glBindTexture(GL_TEXTURE_2D,t[0]);
  unsigned char source[128*64*4];
  for(unsigned i=0;i<sizeof(source);++i)source[i]=((i*31)^(i/64))&255;
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,128,64,0,GL_RGBA,GL_UNSIGNED_BYTE,source);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
  const EGLAttrib preserve[]={EGL_IMAGE_PRESERVED,EGL_TRUE,EGL_NONE};
  auto image=eglCreateImage(d,ctx,EGL_GL_TEXTURE_2D,reinterpret_cast<EGLClientBuffer>(uintptr_t(t[0])),preserve);assert(image);
  glBindTexture(GL_TEXTURE_EXTERNAL_OES,t[1]);
  auto bind=(PFNGLEGLIMAGETARGETTEXTURE2DOESPROC)eglGetProcAddress("glEGLImageTargetTexture2DOES");assert(bind);
  bind(GL_TEXTURE_EXTERNAL_OES,image);assert(glGetError()==GL_NO_ERROR);
  glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glEnable(GL_CULL_FACE);
  GLuint array,buffer;glGenVertexArrays(1,&array);glGenBuffers(1,&buffer);
  auto check=[&](){GLint a,b;glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&a);glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&b);assert(GLuint(a)==array&&GLuint(b)==buffer);assert(glGetError()==GL_NO_ERROR);};
  glBindVertexArray(array);glBindBuffer(GL_ARRAY_BUFFER,buffer);
  crow::EyeTriangle tri;tri.Init(-1,uv);assert(!tri.Ready());tri.Init(position,uv);assert(tri.Ready());check();
  for(int inset : {0,12})for(int side : {0,1}){
    unsigned char result[2][W*H*4];
    for(int mode : {0,1}){
      glViewport(inset,inset,W-2*inset,H-2*inset);glClearColor(.12,.34,.56,1);glClear(GL_COLOR_BUFFER_BIT);
      if(!mode){
        glBindVertexArray(0);glBindBuffer(GL_ARRAY_BUFFER,0);
        const GLfloat l=.5f*side,r=l+.5f,coords[]={l,0,l,1,r,0,r,1};
        glVertexAttribPointer(position,3,GL_FLOAT,GL_FALSE,0,sVerticies);glEnableVertexAttribArray(position);
        glVertexAttribPointer(uv,2,GL_FLOAT,GL_FALSE,0,coords);glEnableVertexAttribArray(uv);
        glDrawArrays(GL_TRIANGLE_STRIP,0,4);
        glBindVertexArray(array);glBindBuffer(GL_ARRAY_BUFFER,buffer);
      }else tri.Draw(side);
      glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,result[mode]);check();
    }
    int diff=0,max=0,nonflat=0;for(unsigned i=0;i<sizeof(result[0]);i++){
      int err=abs(int(result[0][i])-int(result[1][i]));diff+=err!=0;if(err>max)max=err;
      if(i>=4&&result[1][i]!=result[1][i-4])++nonflat;
    }
    printf("eye %d inset %d: %d channels differ, max change %d, varied channels %d\n",side,inset,diff,max,nonflat);
    assert(nonflat>5000&&max<=1);
  }
  tri.Shutdown();check();assert(!tri.Ready());tri.Init(position,uv);assert(tri.Ready());tri.Shutdown();check();
  eglDestroyImage(d,image);eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,ctx);eglDestroySurface(d,surf);eglTerminate(d);
}
