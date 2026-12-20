/* SPDX-License-Identifier: MPL-2.0 */
#pragma once

/* Return only after both keys have been released. A held HOME at the next
 * boot would otherwise put the instrument in read-only safe mode. */
enum { EXIT_NONE, EXIT_WAIT, EXIT_READY };
static int mode_exit(unsigned buttons, uint32_t now)
{
    static uint32_t start;
    static int tracking, armed;
    const unsigned pair=(1u<<B_HOME) | (1u<<B_GLO);
    if (buttons==pair) {
        if (!tracking) { tracking=1; start=now; }
        if (now-start>=1000u) armed=1;
        return EXIT_WAIT;
    }
    tracking=0;
    if (!armed) return EXIT_NONE;
    if (buttons) return EXIT_WAIT;
    armed=0;
    return EXIT_READY;
}
