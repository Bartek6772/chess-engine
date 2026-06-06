#!/usr/bin/env python3
import matplotlib.pyplot as plt

BUFFER = 50
MINIMUM = 10
MOVES = 40
SYSTEM_OVERHEAD = 00

WTIME: int = 5000
WINC: int = 100

clock: int = WTIME
move = 1
target_sum = 0

x = []
y = []

def median(arr):
    n = len(arr)
    if n % 2 == 0:
        return (arr[n // 2] + arr[n //2 + 1]) // 2
    else:
        return arr[n // 2]
    
def average(arr):
    sum = 0
    for i in arr:
        sum += i
    return sum // len(arr)

# ###### TIME LOGIC ######
def timeLogic() -> int:
    # global remaining_moves

    # ######## EXPECTED:
    # remaining_moves = max(MOVES - move, 20)
    # target = (clock + (remaining_moves - 1) * WINC) // remaining_moves
    # target = min(target, clock // 5) - BUFFER
    # target = max(MINIMUM, target)

    # ######## BUGGED
    # target = clock // 5 - BUFFER
    # target = max(MINIMUM, target)

    # ######## NEW
    target = (clock / 15) + (WINC)
    target = max(target, MINIMUM)

    return int(target)


# ###### SIMULATION ######
for i in range(MOVES):
    if clock <= 0:
        print(f"TIMEOUT at move {move}")
        break

    target: int = timeLogic()
    if i % 5 == 0 or i == 0 or i == MOVES - 1:
        print(f"#{move}: {target}ms - {clock}")

    x.append(move)
    y.append(target)

    target_sum += target + SYSTEM_OVERHEAD
    move += 1
    clock += WINC - target - SYSTEM_OVERHEAD

# ###### RESULTS ######
game_time = WTIME + (MOVES) * WINC
print(f"Simulated {MOVES} moves, Remaining time on clock: {clock}")
print(f"Time used: {target_sum}, Game time: {game_time}, Usage {round(target_sum * 100 / game_time)}%")
print(f"Average: {average(y)}, Median: {median(y)}")

plt.plot(x, y, marker='o')
plt.grid()
plt.xlabel('Move')
plt.ylabel('Time [ms]')
plt.title('Time per move')
plt.savefig('plot.png')