// Write sampled strands as linear Alembic curves without spline knots.
#include <Alembic/AbcGeom/All.h>
#include <Alembic/AbcCoreOgawa/All.h>
#include <string>
#include <fstream>
#include <vector>
using namespace Alembic::AbcGeom;
int main(int argc,char** argv){
    if(argc!=4) return 1;
    std::ifstream input(argv[1],std::ios::binary);
    int32_t n=0,k=0;
    input.read((char*)&n,4).read((char*)&k,4);
    if(!input || n<1 || n>500000 || k<2 || k>64) return 2;
    std::vector<V3f> points(n*k);
    std::vector<float> widths(n*k);
    std::vector<int32_t> counts(n,k);
    input.read((char*)points.data(),points.size()*sizeof(V3f));
    input.read((char*)widths.data(),widths.size()*sizeof(float));
    if(!input || input.peek()!=EOF) return 3;
    OArchive archive(Alembic::AbcCoreOgawa::WriteArchive(),argv[2]);
    OCurves curves(archive.getTop(),argv[3]);
    OCurvesSchema::Sample sample(P3fArraySample(points),Int32ArraySample(counts),kLinear,kNonPeriodic,
        OFloatGeomParam::Sample(FloatArraySample(widths),kVertexScope));
    sample.setBasis(kNoBasis);
    curves.getSchema().set(sample);
    std::vector<V3f> pigment(n*k);
    const std::string style(argv[3]);
    const float tint=style=="RavenBuzz" ? .21f : style=="RavenCrest" ? .58f : 1.f;
    for(int i=0;i<n;++i){
        float ash=.026f+.058f*((i*7919u)%997)/996.f;
        for(int j=0;j<k;++j) pigment[i*k+j]=V3f(tint*ash*(.53f+.47f*std::min(j/6.f,1.f)));
    }
    OV3fGeomParam color(curves.getSchema().getArbGeomParams(),"groom_color",false,kVertexScope,1);
    color.set(OV3fGeomParam::Sample(V3fArraySample(pigment),kVertexScope));
}


