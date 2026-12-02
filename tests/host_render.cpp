#include <algorithm>
#include <cassert>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <cstring>
#define PROGMEM
#include "glcdfont.h"
#include "solar.hpp"
struct Bitmap {
 unsigned char pixels[200][200]{};int x=0,y=0,scale=1,fg=0,bg=1;
 void dot(int a,int b,int color){if(a>=0&&a<200&&b>=0&&b<200)pixels[b][a]=color?1:0;}
 void fillScreen(int c){for(auto& row:pixels)for(auto& p:row)p=c?1:0;}
 void setTextColor(int f,int b){fg=f?1:0;bg=b?1:0;}
 void setTextSize(int n){scale=n;}
 void setCursor(int a,int b){x=a;y=b;}
 void print(const char*s){assert(x>=0&&x+int(std::strlen(s))*6*scale<=200&&y>=0&&y+8*scale<=200);while(*s){auto c=static_cast<unsigned char>(*s++);fillRect(x,y,6*scale,8*scale,bg);for(int col=0;col<5;++col)for(int row=0;row<8;++row)if(font[c*5+col]>>row&1)fillRect(x+col*scale,y+row*scale,scale,scale,fg);x+=6*scale;}}
 void fillRect(int a,int b,int w,int h,int c){for(int yy=b;yy<b+h;++yy)for(int xx=a;xx<a+w;++xx)dot(xx,yy,c);}
 void drawLine(int a,int b,int c,int d,int color){int dx=std::abs(c-a),sx=a<c?1:-1,dy=-std::abs(d-b),sy=b<d?1:-1,err=dx+dy;for(;;){dot(a,b,color);if(a==c&&b==d)break;const int e=2*err;if(e>=dy){err+=dy;a+=sx;}if(e<=dx){err+=dx;b+=sy;}}}
 void drawCircle(int a,int b,int r,int color){for(int i=0;i<=r*10;++i){double t=2*solar::pi*i/(r*10);dot(std::lround(a+r*std::cos(t)),std::lround(b+r*std::sin(t)),color);}}
 void fillCircle(int a,int b,int r,int color){for(int dy=-r;dy<=r;++dy)for(int dx=-r;dx<=r;++dx)if(dx*dx+dy*dy<=r*r)dot(a+dx,b+dy,color);}
 void save(const char* path){std::ofstream f(path);f<<"P1\n200 200\n";for(auto& row:pixels){for(auto p:row)f<<(p?0:1)<<' ';f<<'\n';}}
};
int main(){
 solar::Snapshot s{};s.year=2026;s.month=12;s.day=2;s.battery=61;s.millivolts=3800;
 s.hour=11;s.minute=6;s.second=16;solar::calculate(s);assert(std::abs(solar::julianDate(s)-2461376.629351852)<1e-8);
 std::cout<<std::setprecision(12);for(auto q:s.planets)std::cout<<q.longitude<<' '<<q.distance<<'\n';
 Bitmap b;
 for(int page=0;page<2;++page){
  solar::render(b,s,page);b.save(page==0?"dist/previews/home.pbm":"dist/previews/data.pbm");
  unsigned char beforeTick[200][200];std::memcpy(beforeTick,b.pixels,sizeof(beforeTick));
  auto tick=s;tick.second=17;solar::renderClock(b,tick);
  int changed=0;
  for(int y=0;y<200;++y)for(int x=0;x<200;++x)if(beforeTick[y][x]!=b.pixels[y][x]){++changed;assert(x>=4&&x<100&&y>=3&&y<19);}
  assert(changed>0);
  solar::render(b,s,page);
  unsigned char awake[200][200];std::memcpy(awake,b.pixels,sizeof(awake));
  solar::renderHeader(b,s,page,true);
  for(int y=36;y<200;++y)for(int x=0;x<200;++x)assert(awake[y][x]==b.pixels[y][x]);
  b.save(page==0?"dist/previews/home-sleep.pbm":"dist/previews/data-sleep.pbm");
 }
 // Check both headers and both page layouts at year/month transitions and full battery.
 for(auto year:{2026,2028,2050})for(int month=1;month<=12;++month){s.year=year;s.month=month;s.day=1;s.battery=100;solar::calculate(s);for(auto q:s.planets)assert(q.longitude>=0&&q.longitude<360&&q.distance>0);for(int page=0;page<2;++page){solar::render(b,s,page);solar::renderHeader(b,s,page,true);}}
}
