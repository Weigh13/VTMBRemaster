# This port keeps the original's rules

OpenBL changes a number of the game's rules on purpose ([GAMEPLAY_DIFFERENCES.md](GAMEPLAY_DIFFERENCES.md)). This fork takes the original's instead (`sim::original_rules`, on by default; OpenBL's own tests turn it off):

| What | OpenBL | Here, as in the original |
|---|---|---|
| The werewolf | Every damage counts against its 80 health | Nothing hurts it; only the observatory's doors kill it ([werewolf.md](scripting/werewolf.md#it-can-be-killed)) |
| Zygaena | What he throws hurts; he never steps back and strikes from against the enemy | It shoves; he steps back as other fighters do ([zygaena.md](scripting/zygaena.md#openbls)) |
| Ming Xiao, the Sheriff's bat | What they throw hurts | It shoves ([ming_xiao.md](scripting/ming_xiao.md#her-throws)) |
| Shots | More in the head, less from afar | The same everywhere, but for a zombie's head |
| Staking | A bolt or a heavy blow may freeze a vampire | Nothing of the kind |
| Blocking | Adds Dexterity; in time it always blocks; else half the damage | A raised guard lets a good roll count, no more |
| Heavy blows | Throw by a chance, the player too | Throw every NPC they are made to throw; the player staggers |
| Potence | Some of it comes through a block | Strength like any other |
| Melee attacks | Turn to an enemy about there, and have weight | Go where the view looks |
| Loose things | Hurt whom they are thrown or shoved at, wear out as shields, are cover | As before |
| Cover at walls, the camera over the shoulder, the crosshair in third person | On | Off; in the options |
| Alternative Balancing (enemies' and hunters' powers, talking from Obfuscate, animals as witnesses, a frenzy with the hands full) | On | Off; in the options |
| Hunted music, hungry hearts, small sounds, music on the beat | On | Off; in the options |

Corrections of the original's faults (a quest that could not end, a crash, a bonus counted twice) are kept, and so are changes to the picture, the controls and the camera.

Corrected here besides (OpenBL had them otherwise, the original not):

- **A body tells nobody of the player.** People run from one; only what the player has done is reported (`0x102aebf2`). Downtown's two gangs fight by themselves, and had the police after the player.
- **Arriving in a map**, the landmark's `OnEnterMapHere` comes before `logic_auto`'s `OnMapLoad` (that thinks 0.2 s later). The other way round, the placeholder of the cut Nines cinematic came up in Downtown's sewers.
- **An item's picture** whose turning sequence names no activity turns all the same.
