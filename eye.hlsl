cbuffer Life : register(b0) {
 float2 res; float t, scale;
 float2 look; float aperture, dilation;
 float light, density, scatter, eclipse;
 float lattice, glitch, flare, wave;
 float sweep, blur, pulse, transparent;
};
Texture2D field : register(t0);
Texture2D glyph : register(t1);
Texture2D eye : register(t2);
SamplerState samp : register(s0);
static const float pi=3.14159265;
float hash(float2 p){
 float3 q=frac(p.xyx*float3(.1031,.1030,.0973));
 q+=dot(q,q.yzx+33.33);
 return frac((q.x+q.y)*q.z);
}
float n(float2 p){return field.SampleLevel(samp,(p+.5)/512,0).r;}
float f(float2 p){return n(p)*.55+n(p*2.11)*.27+n(p*4.32)*.13+n(p*8.8)*.05;}
float band(float x,float w){return saturate(1-abs(x)/w);}
float2 uv(float2 p){return .5+p*scale/res;}
float4 screen(uint i:SV_VertexID):SV_Position{
 return float4(float2(i==2?3:-1,i==1?3:-1),0,1);
}
float font(float2 cell,float id){
 return glyph.SampleLevel(samp,(float2(fmod(id,16),floor(id/16))+cell)/float2(16,8),0).r;
}
float4 organ(float4 pos:SV_Position):SV_Target{
 float2 p=(pos.xy-res*.5)/scale;
 float x=p.x,y=p.y;
 float grain=hash(floor(pos.xy));
 float dustiness=hash(floor(p*196));
 float2 cell=p*float2(108,71);
 float bit=hash(floor(cell));
 float ascii=font(frac(cell),33+floor(bit*89));
 float2 drift=float2(.017*t,0);
 float skin=f(p*9+drift);
 float grit=f(p*74+skin*3);
 float arch=max(0,1-pow(abs(x),1.72));
 float seam=.074-.119*x*x-.023*x+.012*sin(x*6+t*.32);
 float top=seam-aperture*.598*arch*(1-.08*x);
 float bot=seam+aperture*.37*arch*(1+.12*x);
 float d=min(y-top,bot-y);
 float edge=d+.017*(grit-.5);
 float mask=smoothstep(-.003,.003,edge)*smoothstep(0,.035,1-abs(x));
 // Folded skin and broken, backlit lash lines.
 float s=y<seam?top-y:y-bot;
 float h=s-.035*(skin-.5)-.014*(grit-.5);
 float fold=h-(.063+.063*arch+.037*x);
 float rim=band(h-.012,.016)*.8+band(h-.033,.025)*.22+
   band(fold,.047)*(.25+.53*skin)+band(fold+.038,.009)*.32+band(fold-.073,.024)*.13;
 rim*=smoothstep(0,.22,1.08-abs(x))*(y<seam?.86:.65);
 rim*=saturate((grit*.65+bit*.35-.37)*5)*(.14+1.26*ascii+.51*dustiness);
 float fog=exp(-7*abs(s))*saturate(1.2-abs(x))*skin*.12;
 float3 col=float3(1,.069,.036)*(rim+fog);
 col+=float3(.49,.042,.018)*ascii*step(.92,bit)*smoothstep(.06,.18,s)*saturate(1.38-length(p))*saturate(sin(t*1.5+bit*533));
 if(mask>0){
  // Curved globe. Rotate the surface normal into the gaze basis.
  float3 normal=normalize(float3(p,sqrt(max(.001,1.13-dot(p,p)))));
  float3 axis=normalize(float3(look,sqrt(max(.01,1.13-dot(look,look)))));
  float3 right=normalize(float3(axis.z,0,-axis.x));
  float2 q=1.063*float2(dot(normal,right),dot(normal,cross(axis,right)));
  float r=length(q)/.503;
  float a=atan2(q.y,q.x)+.023*sin(.49*t);
  float2 st=p-.68*look;
  float veins=0;
  [unroll] for(int j=0;j<3;j++){
   float2 v=st*float2(3,11)*(1+j*.83);
   float lineY=v.y+1.75*f(v*.43+j*5)+.4*f(v*2)+.26*sin(v.x*3+j);
   veins+=band(frac(lineY)-.5,.057)*n(v*.51);
  }
  float shade=smoothstep(0,.18,d)*.64+.36;
  float flesh=(.24+.67*skin+.24*grit-.55*veins)*(.28+.83*normal.z);
  float3 globe=float3(1,.084,.048)*flesh;
  globe+=float3(.52,.17,.12)*veins*veins;
  if(r<1.08){
   // Periodic fibre coordinates with depth-dependent twisting and radial crypts.
   float2 dir=float2(cos(a),sin(a));
   float2 u=dir*(1+.042*r);
   float twist=(f(u*8+r*2)-.5)*.056;
   float2 b=dir+float2(-dir.y,dir.x)*twist;
   float rr=r+.03*sin(16*a)*sin(5*r)+.07*dilation*(1-r);
   float co=f(b*23+rr*3);
   float fine=n(b*112+rr*6+co*2);
   float threads=n(b*208+rr*9);
   float ring=rr+.153*(co-.5)+.042*(fine-.5);
   float crypt=band(ring-.59,.079)+.54*band(ring-.76,.026);
   float fil=.15+.72*co+.54*fine+.37*threads+.38*crypt;
   fil*=.62+.52*f(b*13+rr*5);
   fil*=.8+.21*sin(24*ring+co*5)+.12*sin(84*ring);
   fil+=.39*band(r-.935,.012);
   fil*=1-.77*smoothstep(.81,1,r);
   float2 z=q/.503;
   float slit=abs(z.x)/(.119+.153*dilation)+pow(abs(z.y/(.765+.085*dilation)),1.64);
   float pupil=lerp(slit,r*.45,eclipse);
   fil+=.59*band(pupil-1.14,.16);
   fil+=wave>=0?1.2*band(r-wave,.094):0;
   float geo=0;
   [unroll] for(int k=0;k<3;k++){
    float phi=a+t*(k==1?-1.26:.81)+k*.35;
    geo+=band(r*cos((frac(phi*3/pi)-.5)*pi/3)-.42-.144*k,.006);
   }
   fil+=lattice*(geo+band(frac(a*24/pi+t)-.5,.075)*band(r-.82,.062));
   float3 iris=float3(fil,.046*fil+.39*(max(0,fil-.78)*max(0,fil-.78)),.039*fil+.14*max(0,fil-1));
   iris*=smoothstep(.985,1.025,pupil);
   globe=lerp(iris,globe,smoothstep(.966,1.046,r+.033*(grit-.5)));
  }
  globe*=shade*(1-eclipse*(1-smoothstep(.73,.93,length(q))));
  // Wet corneal reflections and tearline.
  float2 glass=p-.42*look;
  float2 g=glass+float2(.265,.224)+.006*(grit-.5);
  g.y-=.68*g.x*g.x-.36*g.x;
  float shine=exp(-19*length(g))*.71;
  shine+=smoothstep(.009,0,max(abs(g.x)-.067,abs(g.y)-.032))*step(.006,abs(g.x+.012))*1.9;
  shine+=1.3*band(length(g+float2(.108,.006)),.021);
  shine+=.53*band(length(glass-float2(-.13,-.08))-.604,.034)*smoothstep(.1,.48,-glass.x)*grit;
  shine+=band(bot-y-.016,.008)*grit*grit*1.36;
  shine+=.42*band(length(glass)-.42,.009)*saturate(glass.y*4)*grit;
  globe+=shine*float3(1,.79,.67)*(1-eclipse);
  globe*=.84+.157*dustiness+.24*ascii+.08*grain;
  col=lerp(col,globe,mask);
 }
 col*=light+flare*1.44;
 return float4(col,1);
}
float3 tap(float2 v){return eye.SampleLevel(samp,clamp(v,.001,.999),0).rgb;}
float4 finish(float4 pos:SV_Position):SV_Target{
 float2 v=pos.xy/res;
 float row=hash(float2(floor(v.y*56),floor(t*24)));
 v.x+=glitch*(row-.5)*.22*step(.67,row);
 float2 p=(v-.5)*res/scale;
 float2 dx=float2(.0016+.027*blur+.016*glitch,0)*scale/res;
 float3 c=tap(v);
 c.r=lerp(c.r,tap(v+dx).r,.36);
 c.b=tap(v-dx).b;
 float3 glow=0;
 [unroll] for(int i=0;i<12;i++){
  float2 off=float2(cos(i*2.4),sin(i*2.4))*(.004+i*.004);
  glow+=tap(v+off*scale/res);
 }
 glow/=12;
 c=lerp(c,glow,blur)+glow*(.19+flare*.7);
 c*=1-.145*(.5+.5*cos(pos.y*3.14159));
 c*=.945+.11*hash(floor(pos.xy)+floor(t*32));
 c*=1-smoothstep(.02,.75,scatter);
 if(sweep>=0)c+=float3(1,.24,.16)*(.65*band(v.y-sweep,.002)+.14*band(v.y-sweep,.056));
 c+=float3(.21,.012,.006)*glitch*step(.87,row);
 return float4(c,lerp(1,saturate(max(c.r,max(c.g,c.b))*1.53),transparent));
}
struct Quad {float4 pos:SV_Position;float2 tex:TEXCOORD;float4 color:COLOR;};
float2 corner(uint i){return float2(i==1||i==4||i==5,i==2||i==3||i==5);}
Quad dust(uint id:SV_VertexID){
 float i=floor(id/6.0);
 float2 seed=float2(hash(float2(i,1)),hash(float2(i,2)));
 float a=hash(float2(i,3)), b=hash(float2(i,4));
 float2 home=(seed-.5)*float2(2.21,1.34);
 float3 c=tap(uv(home));
 float phase=frac(t*(.043+.063*b)+a);
 float escape=pow(saturate(sin(phase*6.283)),9);
 float2 dir=float2(cos(79*b),sin(79*b));
 float2 p=home+dir*(scatter*(.14+1.12*a)+escape*.33*a);
 p.y-=escape*.23;
 p+=.008*sin(t*1.7+seed*72);
 float beat=pulse<0?0:band(length(home)-pulse,.12);
 p+=home*.039*beat;
 float size=(.0013+.0039*b*b+.004*beat+.004*scatter+.0027*step(.959,a))*scale;
 float2 st=corner(id%6);
 float2 xy=(p*scale+(st-.5)*max(size,1.1))*2/res;
 Quad o;
 o.pos=float4(xy.x,-xy.y,0,1);
 o.tex=st;
 float spark=step(.959,a)*(.32+.84*escape)*smoothstep(.25,.72,length(home));
 o.color=float4((c*(.24+.72*escape+scatter*1.5)+float3(1,.21,.15)*spark)*density*(.67+.33*sin(3*t+91*b)+beat*4),1);
 return o;
}
float4 ember(Quad o):SV_Target{return float4(o.color.rgb,saturate(o.color.r));}
Quad letters(float2 xy:POSITION,float2 tex:TEXCOORD,float4 color:COLOR){
 Quad o;o.pos=float4(xy/res*float2(2,-2)+float2(-1,1),0,1);o.tex=tex;o.color=color;return o;
}
float4 ink(Quad o):SV_Target{
 float m=o.tex.x<0?1:glyph.SampleLevel(samp,o.tex,0).r;
 return float4(o.color.rgb*m,m);
}


