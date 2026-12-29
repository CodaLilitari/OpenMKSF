/* OpenMKSF: more of a level to the left and the right, for a wide picture (--widescreen).
 *
 * The toolkit's GTE then puts everything nearer to the middle, so that more fits in. The game leaves out what lies beyond the edges
 * of its own picture, and has to be told that they are farther out.
 */
#include "devices.h"
#include "extras.h"

int32_t extra_half_width(int32_t half_width) {
    int num = 1, den = 1;
    psx_gte_get_widescreen(&num, &den);
    return num == den ? half_width : (int32_t)(((int64_t)half_width * den + num - 1) / num);
}
