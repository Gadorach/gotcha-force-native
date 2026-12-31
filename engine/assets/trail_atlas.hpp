#pragma once
#include "engine/assets/source_trail.hpp"
#include "engine/assets/tpl.hpp"

namespace gf {
// One-based picture keys select consecutive 33-row tables. Key zero is
// reserved for colour-only ribbons. Keep only normalised coordinates after upload.
inline constexpr unsigned kTrailPictureBytes=kSourceTrailPictureRows*8;
inline constexpr unsigned kTrailPictureLimit=16;
inline constexpr unsigned kTrailAtlasBytes=1u<<20;
struct TrailAtlas {
    std::vector<SourceTrailPicture> pictures;
    bool decode(ByteView tpl,ByteView tables,unsigned required,TplImage* image,std::string* error){
        pictures.clear();
        if(image)*image={};
        const auto fail=[&](const char* why){if(error)*error=std::string("trail atlas: ")+why;return false;};
        if(!image||!required||required>kTrailPictureLimit||tpl.size>kTrailAtlasBytes||
           !tables.contains(0,required*kTrailPictureBytes)||tables.size!=required*kTrailPictureBytes)
            return fail("picture count or size");
        u32 count=0;
        TplImage decoded;
        if(!tpl_image_count(tpl,&count,error)||count!=1||!tpl_decode(tpl,0,&decoded,error)||
           decoded.width>1024||decoded.height>1024)return fail("expected one bounded TPL image");
        std::vector<SourceTrailPicture> next(required);
        for(unsigned i=0;i<required;++i){
            const ByteView bytes{tables.data+i*kTrailPictureBytes,kTrailPictureBytes};
            if(!source_trail_picture_decode(u16(i),bytes,&next[i],error))return false;
            for(auto& row:next[i].rows)for(auto* uv:{&row.first,&row.second}){
                auto& [x,y]=*uv;
                if(x<0||x>decoded.width||y<0||y>decoded.height)return fail("coordinate outside image");
                x/=f32(decoded.width);y/=f32(decoded.height);
            }
        }
        pictures=std::move(next);*image=std::move(decoded);
        return true;
    }
};
} // namespace gf
