#pragma once
#include <cmath>
#include <cstdio>

namespace solar {
constexpr double pi = 3.14159265358979323846;
constexpr double rad = pi / 180.0;
// NASA/JPL approximate positions, Table 1 (1800-2050), J2000 ecliptic.
// https://ssd.jpl.nasa.gov/planets/approx_pos.html
constexpr double base[8][6] = {
 {.38709927,.20563593,7.00497902,252.25032350,77.45779628,48.33076593},
 {.72333566,.00677672,3.39467605,181.97909950,131.60246718,76.67984255},
 {1.00000261,.01671123,-.00001531,100.46457166,102.93768193,0},
 {1.52371034,.09339410,1.84969142,-4.55343205,-23.94362959,49.55953891},
 {5.202887,.04838624,1.30439695,34.39644051,14.72847983,100.47390909},
 {9.53667594,.05386179,2.48599187,49.95424423,92.59887831,113.66242448},
 {19.18916464,.04725744,.77263783,313.23810451,170.95427630,74.01692503},
 {30.06992276,.00859048,1.77004347,-55.12002969,44.96476227,131.78422574}
};
constexpr double rate[8][6] = {
 {.00000037,.00001906,-.00594749,149472.67411175,.16047689,-.12534081},
 {.00000390,-.00004107,-.00078890,58517.81538729,.00268329,-.27769418},
 {.00000562,-.00004392,-.01294668,35999.37244981,.32327364,0},
 {.00001847,.00007882,-.00813131,19140.30268499,.44441088,-.29257343},
 {-.00011607,-.00013253,-.00183714,3034.74612775,.21252668,.20469106},
 {-.00125060,-.00050991,.00193609,1222.49362201,-.41897216,-.28867794},
 {-.00196176,-.00004397,-.00242939,428.48202785,.40805281,.04240589},
 {.00026291,.00005105,.00035372,218.45945325,-.32241464,-.00508664}
};
constexpr const char* names[] = {"MERCURY","VENUS","EARTH*","MARS","JUPITER","SATURN","URANUS","NEPTUNE"};
constexpr const char* shortNames[] = {"MER","VEN","EAR","MAR","JUP","SAT","URA","NEP"};
struct Planet { double longitude, distance; };
struct Snapshot {
 int year, month, day, hour, minute, second, battery, millivolts;
 Planet planets[8];
};
inline double julianDate(const Snapshot& s) {
 const int a=(14-s.month)/12, y=s.year+4800-a, m=s.month+12*a-3;
 const int jdn=s.day+(153*m+2)/5+365*y+y/4-y/100+y/400-32045;
 return jdn-0.5+(s.hour-8+s.minute/60.0+s.second/3600.0)/24.0;
}
inline void calculate(Snapshot& s) {
 const double t=(julianDate(s)-2451545.0)/36525.0;
 for (int n=0;n<8;++n) {
  double v[6];for(int k=0;k<6;++k)v[k]=base[n][k]+rate[n][k]*t;
  const double a=v[0],e=v[1],inc=v[2]*rad,w=(v[4]-v[5])*rad,o=v[5]*rad;
  const double M=std::remainder(v[3]-v[4],360.0)*rad;
  double E=M;
  for(int j=0;j<12;++j)E-=(E-e*std::sin(E)-M)/(1-e*std::cos(E));
  const double xp=a*(std::cos(E)-e),yp=a*std::sqrt(1-e*e)*std::sin(E);
  const double x=(std::cos(w)*std::cos(o)-std::sin(w)*std::sin(o)*std::cos(inc))*xp+(-std::sin(w)*std::cos(o)-std::cos(w)*std::sin(o)*std::cos(inc))*yp;
  const double y=(std::cos(w)*std::sin(o)+std::sin(w)*std::cos(o)*std::cos(inc))*xp+(-std::sin(w)*std::sin(o)+std::cos(w)*std::cos(o)*std::cos(inc))*yp;
  s.planets[n]={std::fmod(std::atan2(y,x)/rad+360.0,360.0),a*(1-e*std::cos(E))};
 }
}
struct Rect { int x,y,w,h; };
inline bool intersects(const Rect&a,const Rect&b,int gap=0) {
 return a.x<b.x+b.w+gap&&a.x+a.w+gap>b.x&&a.y<b.y+b.h+gap&&a.y+a.h+gap>b.y;
}
template<class Display> void text(Display& d,int x,int y,const char* s) { d.setCursor(x,y);d.print(s); }
template<class Display> void renderClock(Display& d,const Snapshot& s) {
 char line[12];
 std::snprintf(line,sizeof(line),"%02d:%02d:%02d",s.hour,s.minute,s.second);
 d.setTextColor(0,0xffff);d.fillRect(4,3,96,16,0xffff);
 d.setTextSize(2);text(d,4,3,line);d.setTextSize(1);
}
template<class Display> void renderHeader(Display& d,const Snapshot& s,int page,bool sleeping) {
 constexpr int black=0,white=0xffff;
 d.setTextSize(1);d.setTextColor(black,white);d.fillRect(0,0,200,36,white);
 char line[40];
 if(sleeping) {
  d.fillRect(0,0,200,21,black);d.setTextColor(white,black);
  d.setTextSize(2);text(d,4,3,"SLEEP");d.setTextSize(1);
  text(d,118,3,"LAST");
  std::snprintf(line,sizeof(line),"%02d:%02d:%02d",s.hour,s.minute,s.second);text(d,148,3,line);
  std::snprintf(line,sizeof(line),"BAT%3d%% %d/2",s.battery,page+1);text(d,130,12,line);
  d.setTextColor(black,white);text(d,4,25,"PRESS PWR TO WAKE");
  std::snprintf(line,sizeof(line),"%02d-%02d",s.month,s.day);text(d,164,25,line);
 } else {
  renderClock(d,s);
  std::snprintf(line,sizeof(line),"BAT %d%%",s.battery);text(d,146,3,line);text(d,152,13,"AWAKE");
  std::snprintf(line,sizeof(line),"%04d-%02d-%02d",s.year,s.month,s.day);text(d,4,25,line);
  std::snprintf(line,sizeof(line),"UP/DOWN %d/2",page+1);text(d,134,25,line);
 }
 d.drawLine(4,35,195,35,black);
}
template<class Display> void render(Display& d,const Snapshot& s,int page) {
 constexpr int black=0,white=0xffff;
 d.fillScreen(white);d.setTextColor(black,white);
 char line[40];
 renderHeader(d,s,page,false);
 if(page==0) {
  constexpr int cx=100,cy=111,radius=59;
  d.drawCircle(cx,cy,radius,black);
  for(int angle=0;angle<360;angle+=10) {
   const double a=angle*rad;const int end=radius+(angle%30==0?5:2);
   d.drawLine(std::lround(cx+radius*std::cos(a)),std::lround(cy-radius*std::sin(a)),std::lround(cx+end*std::cos(a)),std::lround(cy-end*std::sin(a)),black);
  }
  text(d,179,107,"0");text(d,94,38,"90");text(d,3,107,"180");text(d,91,178,"270");
  int px[8],py[8];Rect labels[8];
  for(int n=0;n<8;++n) {
   const double a=s.planets[n].longitude*rad;const int r=8+n*7;
   px[n]=std::lround(cx+r*std::cos(a));py[n]=std::lround(cy-r*std::sin(a));
  }
  for(int n=0;n<8;++n) {
   double best=1e12;Rect chosen{};
   for(int dx=-27;dx<=18;dx+=3)for(int dy=-20;dy<=16;dy+=3) {
    Rect candidate{px[n]+dx,py[n]+dy,18,8};
    if(candidate.x<22||candidate.x+18>177||candidate.y<49||candidate.y+8>173)continue;
    double score=(dx+9)*(dx+9)+(dy+4)*(dy+4);
    for(int k=0;k<n;++k)if(intersects(candidate,labels[k],2))score+=10000;
    for(int k=0;k<8;++k) {const int r=k==2?5:3;if(intersects(candidate,{px[k]-r,py[k]-r,2*r+1,2*r+1},1))score+=10000;}
    if(intersects(candidate,{cx-4,cy-4,9,9},1))score+=10000;
    if(score<best){best=score;chosen=candidate;}
   }
   labels[n]=chosen;
   const int anchorX=chosen.x+9,anchorY=chosen.y+4;
   d.drawLine(px[n],py[n],anchorX,anchorY,black);
   d.fillRect(chosen.x-1,chosen.y-1,20,10,white);
   text(d,chosen.x,chosen.y,shortNames[n]);
  }
  d.fillCircle(cx,cy,2,black);
  for(int n=0;n<8;++n){d.fillCircle(px[n],py[n],2,black);if(n==2)d.drawCircle(px[n],py[n],4,black);}
  d.drawLine(4,188,195,188,black);text(d,4,191,"J2000 / ANGLE TRUE; R SCALED");
 } else {
  text(d,4,43,"  BODY      LON     SUN/AU");
  for(int n=0;n<8;++n) {
   std::snprintf(line,sizeof(line),"%d %-8s %5.1f  %6.3f",n+1,names[n],s.planets[n].longitude,s.planets[n].distance);
   text(d,4,58+n*16,line);
  }
  d.drawLine(4,188,195,188,black);
  std::snprintf(line,sizeof(line),"*EARTH: EM BARYCENTER | %dmV",s.millivolts);text(d,4,191,line);
 }
}
}
