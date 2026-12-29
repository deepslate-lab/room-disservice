"""Pretend nights, to pick rent and timers. A rough model: the times per job are guesses until real people play."""
import random, statistics as st, sys
# Bigger hotel: every job includes walking between floors.
JOBS = {"scream": 20, "head": 58, "vase": 34, "luggage": 48, "cold": 24, "dark": 24, "green": 55, "dinner": 48,
        "dance": 28, "story": 28, "hide": 48, "armchair": 55, "colleague": 40, "cat": 60, "wine": 52}
REPAIR = 28   # walk there and hit it six times

def night(n, staff, skill, scale):
    """skill 1 = decent, 1.6 = clumsy. scale(staff) -> (patience factor, rest factor, rent factor)"""
    pf, rf, _ = scale(staff)
    money, T = 0.0, 360.0
    free = [0.0] * staff            # when each person is next free
    guests = 3 + (staff >= 4) + (staff >= 6)
    breaks, b = [], 95 if n == 1 else 55
    while b < T:
        breaks.append(b); b += random.uniform(55, 85) * min(1.6, max(0.6, rf))
    ev = [(2 + 14 * i + 6 * skill + 9, i, 0) for i in range(guests)]   # time of next want, guest, wants so far
    missed = 0
    while ev:
        ev.sort(); t, g, k = ev.pop(0)
        if t > T: continue
        while breaks and breaks[0] < t:
            b = breaks.pop(0); w = min(range(staff), key=lambda i: free[i]); free[w] = max(free[w], b) + REPAIR * skill; money += 10 - 5 * max(0, int((free[w] - b) / 10))
        patience = max(FLOOR, START - DROP * n) * pf
        kind = "ready" if k == 0 and random.random() < 0.75 / skill ** 0.5 else "green" if k == 0 else "luggage" if k == 1 else random.choice(list(JOBS))
        who = min(range(staff), key=lambda i: free[i])
        need = 2 if kind == "ready" else random.lognormvariate(0, 0.35) * JOBS[kind] * skill
        start = max(t + (0 if kind == "ready" else 3), free[who] if kind != "ready" else t)
        if start - t < patience: done = start + need
        else: done = 1e9
        if kind != "ready" and done < 1e9: free[who] = min(done, t + patience)
        if done - t < patience:
            if done < T: money += 20 + 0.6 * (patience - (done - t))
            ev.append((done + random.uniform(9, 16) * rf + 1.5, g, k + 1))
        else:
            missed += 1; money -= 15
            end = t + patience
            if random.random() < 0.5 / skill: money += 60; busy = 25
            else: money -= 40 + 30 * 0.7; busy = 40
            free[random.randrange(staff)] = end + busy
            ev.append((end + busy + 15, g, k + 1))
    return money, missed

def table(scale, rent):
    for skill, name in ((1.0, "decent"), (1.6, "clumsy")):
        print(name)
        for staff in (1, 2, 3, 4, 6, 8):
            row = []
            for n in (1, 3, 6):
                r = [night(n, staff, skill, scale) for _ in range(1500)]
                m = [x[0] for x in r]; due = rent(n) * scale(staff)[2]
                row.append("night %d: earn %4.0f, rent %3.0f, paid %3.0f%%, missed %.1f" % (n, st.mean(m), due, 100 * sum(x >= due for x in m) / len(m), st.mean(x[1] for x in r)))
            print("  %d staff | " % staff + " | ".join(row))

START, DROP, FLOOR = 118, 6, 58   # match RDGhost.cpp

random.seed(1)
def scaled(s):
    """Matches ARDHotel::PatienceFactor, RestFactor and GetRent."""
    x = min(s, 8) - 1
    return {1: 2.0, 2: 1.45, 3: 1.2, 4: 1.1}.get(s, 1.0), {1: 2.8, 2: 1.7}.get(s, max(0.3, 1.45 - 0.17 * x)), 0.5 + 0.17 * x
table(scaled, lambda n: 40 + 40 * n + 8 * n * n)
