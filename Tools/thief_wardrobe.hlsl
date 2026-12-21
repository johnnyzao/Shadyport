// Masks are evaluated in the bind pose and follow the textured features at triangle boundaries.
const float3 pigment = lerp(Source * 12.92, 1.055 * pow(max(Source, 0), 1.0 / 2.4) - .055,
                            step(.0031308, Source));
const float luma = dot(Source, float3(.2126, .7152, .0722));
const float x = abs(Bind.x);
const float y = -Bind.y;
const float z = Bind.z;
const float r = pigment.r, g = pigment.g, b = pigment.b;
const float teal = smoothstep(.01, .07, min(g, b) - r);
const float3 skin = saturate(Source * lerp(1, TintSkin / float3(.745, .418, .252), .65));
float3 color = Source;

#if SHADYPORT_CABECA
const float hairline = 170.5 - 4.8 * smoothstep(-6, 4, y);
const float auburn = smoothstep(1.48, 1.85, r / max(g, .04)) * smoothstep(1.18, 1.55, g / max(b, .04));
const float hair = max(smoothstep(172.3, 173.15, z), smoothstep(hairline - .3, hairline + .65, z) * auburn);
const float brow = (1 - smoothstep(.38, .52, r)) * (1 - teal)
    * smoothstep(164.8, 165.15, z) * (1 - smoothstep(166.85, 167.2, z))
    * smoothstep(1.3, 1.7, x) * (1 - smoothstep(6.2, 6.7, x)) * (1 - smoothstep(-6.5, -5.8, y));
const float2 irisUV = float2((x-3.2)/.86, (z-164)/.58);
const float irisDist = dot(irisUV,irisUV);
const float eyes = (1 - smoothstep(.75, 1.2, irisDist)) * (1 - smoothstep(.49, .57, r)) * (1 - teal)
    * (1 - smoothstep(-8.2, -7.5, y));
const float scarf = teal * (1 - smoothstep(151.5, 152.8, z));
color = lerp(color, skin, StrengthSkin * (1 - max(max(hair, brow), max(eyes, teal))));
color = lerp(color, saturate(TintHair * luma / .065), StrengthHair * hair);
color = lerp(color, saturate(TintBrow * luma / .046), StrengthBrow * brow);
color = lerp(color, saturate(TintEyes * luma / .100), StrengthEyes * eyes * smoothstep(.08,.27,irisDist));
color = lerp(color, saturate(TintScarf * luma / .044), StrengthScarf * scarf);
// Retain the painted facial expression and tame the over-bright scanned neck edge.
const float collar = (1-smoothstep(151.3,152.9,z))*(1-smoothstep(7.5,9.0,x));
color = lerp(color,lerp(float3(.025,.121,.137),TintScarf,StrengthScarf)*(.55+.55*luma),collar);
#else
const float shoes = (1 - smoothstep(8.7, 11.2, z)) * smoothstep(.26, .56, min(r, min(g, b)));
const float trousers = (1 - smoothstep(85, 88, z)) * (1 - shoes);
const float ochre = smoothstep(.024, .128, g - b) * smoothstep(.037, .15, r - b);
const float coat = smoothstep(83, 87, z) * ochre;
const float scarf = smoothstep(138, 142, z) * teal;
const float hands = smoothstep(39, 43, x) * (1 - smoothstep(106, 110, z))
    * smoothstep(.045, .18, r - g) * smoothstep(-.12, -.04, b - g);
color = lerp(color, saturate(TintCoat * luma / .451), StrengthCoat * coat);
color = lerp(color, saturate(TintTrousers * luma / .021), StrengthTrousers * trousers);
color = lerp(color, saturate(TintShoes * luma / .817), StrengthShoes * shoes);
color = lerp(color, saturate(TintScarf * luma / .331), StrengthScarf * scarf);
color = lerp(color, skin, StrengthSkin * hands);
color = lerp(color, saturate(TintGloves * luma / .448), StrengthGloves * hands);
// Rebuild the cloth under the excised satchel and diagonal webbing. The
// underlying atlas still supplies the folds outside the path of the strap.
const float front = 1-smoothstep(-5.0,-2.0,y);
const float back = smoothstep(3,8,y);
const float path = abs(Bind.x - .57*(z-121));
const float strap = (1-smoothstep(3.9,6.5,path))*front;
const float edge = 1-smoothstep(18.5,22.0,x);
const float panel = edge*smoothstep(89,93,z)*(1-smoothstep(149,152,z));
const float weave = sin(22*Bind.x+3*z)*sin(20*z-3*Bind.x);
const float detail = .018*weave*saturate(1-4*fwidth(z));
const float3 original = float3(.818,.442,.078);
const float3 dye = lerp(original,TintCoat,StrengthCoat);
const float3 band = lerp(float3(.019,.059,.089),TintScarf,StrengthCoat);
const float stripe = smoothstep(126.4,126.65,z)*(1-smoothstep(134.7,134.95,z));
const float seam = 1-smoothstep(.04,.13,abs(abs(z-130.7)-4.25));
const float shade = .91+.04*sin(z*.56+Bind.x*.22)+detail;
float3 fabric = lerp(dye,band,stripe)*shade;
fabric *= 1-.27*seam;
const float closure = (1-smoothstep(.30,.49,x))*front;
fabric = lerp(fabric,band*(.68+.21*sin(14*z)),closure);
// The old sash crosses the shoulder above the collar. Replace its full
// path, including the highlights in the baked scan and the sleeve gussets.
const float shoulder = smoothstep(133,139,z);
const float underarm = smoothstep(112,122,z)*(1-smoothstep(136,142,z))*smoothstep(.0,.13,b-r);
const float rib = smoothstep(84.7,85.3,z)*(1-smoothstep(92.7,93.15,z))*(1-smoothstep(18.4,19.5,x));
color = lerp(color,dye*(.72+.45*luma),underarm);
color = lerp(color,fabric,panel*max(shoulder,max(back,max(strap,closure))));
color = lerp(color,band*(.81+.045*sin(Bind.x*14)),rib);
const float innerCollar = smoothstep(145,148,z)*(1-smoothstep(9.8,11.4,length(Bind.xy)));
color = lerp(color,band*(.68+.21*luma),innerCollar);
color *= 1+detail*ochre;
#endif

return color;
