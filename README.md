# Chess Engine

## Leaderboard

```
   # PLAYER                      :  RATING  POINTS  PLAYED   (%)
   1 v6.1                        :  1346.5    51.5     100    52
   2 v6_pruning                  :  1335.9   208.5     300    70
   3 v5.3_aspirations            :  1107.8   242.5     500    48
   4 v5.2_pvs                    :  1077.4   268.0     600    45
   5 v5.1_codebase_refactor      :  1064.1   314.5     650    48
   6 v5_evaluation               :  1052.9   369.5     650    57
   7 v4_pseudo_legal             :   838.7   173.0     400    43
   8 v3.2_time_managment         :   790.5   189.0     300    63
   9 v3.1_better_qsearch         :   684.5   220.5     400    55
  10 v3_captures_optimization    :   534.9   292.5     500    58
  11 v2_tt                       :   370.3   263.0     500    53
  12 v1.3_panic_move             :   222.3   158.5     400    40
  13 v1.2_repetitions            :   213.0   230.0     500    46
  14 v1.1_move_ordering          :   131.1   164.0     400    41
  15 v1_base                     :     0.0    55.0     200    28
```

With v1_base aproximated at 1274 against stockfish 1320.

```
 # PLAYER     :  RATING  ERROR  POINTS  PLAYED   (%)
   1 sf1320     :  1320.0   ----    62.5     111    56
   2 v1_base    :  1274.1   59.6    48.5     111    44

White advantage = -77.89 +/- 30.50
Draw rate (equal opponents) = 21.60 % +/- 4.13
```

Which would give v6.1 strength of about 2620 elo. But v1_base is very likely to be rated too high.

## How to run

Configure, build, test:

```bash
cmake --workflow --preset debug
```

```bash
cmake --workflow --preset release
```

Without tests:

```bash
cmake --preset release
cmake --build --preset release
```