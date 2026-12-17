#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/shape.h>
#include <cstdlib>
#include <unistd.h>
int main(int argc,char** argv){
 if(argc!=5)return 1;
 auto dst=XOpenDisplay(nullptr);
 setenv("XAUTHORITY",argv[2],1);
 auto src=XOpenDisplay(argv[1]);
 if(!src||!dst)return 2;
 auto target=strtoul(argv[3],nullptr,10);
 XSetWindowAttributes a{}; a.override_redirect=True;
 auto win=XCreateWindow(dst,DefaultRootWindow(dst),480,268,960,544,0,CopyFromParent,InputOutput,CopyFromParent,CWOverrideRedirect,&a);
 XStoreName(dst,win,"Astonishia Story Preview");
 XShapeCombineRectangles(dst,win,ShapeInput,0,0,nullptr,0,ShapeSet,Unsorted);
 XMapWindow(dst,win);
 auto gc=XCreateGC(dst,win,0,nullptr);
 while(access(argv[4],F_OK)==0){
  auto im=XGetImage(src,target,0,0,960,544,AllPlanes,ZPixmap);
  if(!im)break;
  XPutImage(dst,win,gc,im,0,0,0,0,960,544);
  XDestroyImage(im);XSync(dst,False);usleep(33333);
 }
}
