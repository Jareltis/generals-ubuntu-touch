$input  a_position, a_texcoord0
$output v_texcoord0

// TheSuperHackers @feature ubuntu-touch 05/12/2026 Present rotation pass. Draws the landscape
// present target into a portrait swapchain: positions are already in clip space and the texture
// coordinates carry the 90/270 degree rotation (and the render-target V flip), computed on the CPU.
// The view and projection of the pass are identity; the model transform only carries the picture
// shift (the picture moves up while the on-screen keyboard covers the field that is typed into).

#include <bgfx_shader.sh>

void main()
{
	gl_Position = mul(u_modelViewProj, vec4(a_position, 1.0));
	v_texcoord0 = a_texcoord0;
}
