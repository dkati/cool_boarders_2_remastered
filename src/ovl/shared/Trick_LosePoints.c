#ifdef NON_MATCHING
/* He fell: the last grab does not count, and spins and flips only a third. PC: a Rodeo or Cork not at all, as when he
   lands it upside down */
void Trick_LosePoints(ShTrick *s) {
    s->both = 0;
    s->spin /= 3;
    s->flip /= 3;
    s->grabs[s->grabs[1] != 0] = 0;
    s->hold = 0;
    s->landing = 0;
    s->alleyoop = 0;
    s->fakie = 0;
    s->toFakie = 0;
    s->backside = 0;
    s->halfTurns = 0;
    s->flips = 0;
    s->grab1 = -1;
    s->grab2 = -1;
    s->made = 0;
#ifdef PORT
    s->pad9 = 0;
    s->pad12 = 0;
#endif
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Trick_LosePoints);
#endif
