// skinned.hlsl without OpenBL's costlier effects: what CharacterRenderer's pixel shader
// variants are made from (rhi::PipelineDesc::variants). Each would leave
// them out anyway, but only once the driver has gone through all of them.
#define OPENBL_PLAIN
#include "skinned.hlsl"
