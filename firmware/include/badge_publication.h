#pragma once
namespace badge {
// Persist selection only after the new image exists; remove the previous image only afterward.
// A reset at any boundary leaves the selected image on disk.
template<class Path,class Exists,class Rename,class Select,class Remove>
bool publish(const Path& previous,const Path& next,Exists exists,Rename rename,Select select,Remove remove) {
    const bool present=exists(next);
    if(!present && !rename(next)) return false;
    if(!select()) {if(!present) remove(next);return false;}
    if(previous!=next) remove(previous);
    return true;
}
}
