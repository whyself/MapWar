#include "Pilot.h"
#include <cstdio>
#include <cstdlib>
using namespace rift;
int main(int argc, char **argv)
{
    int n = argc > 1 ? std::atoi(argv[1]) : 12;
    std::puts(
        "mode,diff,path,seed,room,clears,seconds,kills,taken,perfect,breaks,rank,hp,best,first,roomSeconds");
    for (int mode = 0; mode <= 3; mode++)
        for (int diff = 0; diff < 3; diff++)
            if (mode >= 2 || diff == 1)
                for (int path = 0; path < 3; path++)
                    for (int i = 0; i < n; i++)
                    {
                        Run r;
                        r.start(137 + i, Path(path), diff);
                        Input in{};
                        double first = 0, start = 0, times[9] = {};
                        for (int j = 0;
                             j < 120 * 360 && r.phase != Phase::Fallen && r.phase != Phase::Victory; ++j)
                        {
                            if (r.phase == Phase::Reward)
                            {
                                times[r.room - 1] = r.stats.time - start;
                                start = r.stats.time;
                                r.take(pilot::pick(r));
                                in = {};
                            }
                            if (j % (mode == 3 ? 22 : 10) == 0)
                            {
                                in = pilot::play(r, mode);
                                if (mode == 3 && in.move.length() > .01)
                                {
                                    V d = polar(std::round(in.move.angle() * 8 / Tau) * Tau / 8);
                                    in.move = {std::round(d.x), std::round(d.y)};
                                }
                            }
                            r.step(in);
                            in.skill = in.dash = in.ult = false;
                            if (!first && r.stats.kills)
                                first = r.stats.time;
                            if (r.elapsed > 85)
                                break;
                        }
                        times[r.room - 1] = r.stats.time - start;
                        printf("%d,%d,%d,%u,%d,%d,%.2f,%d,%d,%d,%d,%d,%d,%d,%.2f,", mode, diff, path, r.seed,
                               r.room, r.cleared, r.stats.time, r.stats.kills, r.stats.taken, r.stats.perfect,
                               r.stats.breaks, r.rank, r.hp, r.stats.best, first);
                        for (auto t : times)
                            printf("%.1f ", t);
                        puts("");
                    }
}
