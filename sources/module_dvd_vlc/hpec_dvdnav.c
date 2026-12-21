/* hpec_dvdnav.c — HP Enhanced Collection : lecture d'un champ de la norme DVD que libdvdnav ne transmet pas.
 * Compilé avec les sources de libdvdnav (mêmes options), sans les modifier. GPL v2+ comme elles.
 *
 * hpec_dvdnav_cellule_stc : indicateur « STC discontinuity » (cell_playback_t, IFO) de la cellule n du PGC courant :
 *   1 = l'horloge du disque (SCR/PTS) repart à neuf au début de cette cellule ; 0 = continue ; -1 = inconnu.
 *   pgc_courant (facultatif) reçoit l'identité du PGC courant ; fixe (facultatif) le temps d'image fixe de la cellule
 *   (still_time : 0 = aucune, 255 = infinie). */
#include "config.h"
#include <inttypes.h>
#include <stdlib.h>
#include <stdio.h>
#include <limits.h>
#include <string.h>
#include <sys/time.h>
#include <dvdread/nav_types.h>
#include "dvdnav/dvdnav.h"
#include "vm/decoder.h"
#include "vm/vm.h"
#include "vm/vmcmd.h"
#include "dvdnav_internal.h"

int hpec_dvdnav_cellule_stc( dvdnav_t *nav, int cellule, const void **pgc_courant, int *fixe )
{
    int r = -1;
    if( pgc_courant ) *pgc_courant = NULL;
    if( fixe ) *fixe = 0;
    if( !nav || !nav->vm ) return -1;
    pthread_mutex_lock( &nav->vm_lock );
    pgc_t *pgc = nav->vm->state.pgc;
    if( pgc_courant ) *pgc_courant = pgc;       /* identité du PGC courant (stable tant que le VTS ne change pas) */
    if( pgc && pgc->cell_playback && cellule >= 1 && cellule <= pgc->nr_of_cells )
    {
        r = pgc->cell_playback[cellule - 1].stc_discontinuity ? 1 : 0;
        if( fixe ) *fixe = pgc->cell_playback[cellule - 1].still_time;   /* image fixe en fin de cellule (0 = non) */
    }
    pthread_mutex_unlock( &nav->vm_lock );
    return r;
}
