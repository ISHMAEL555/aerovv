#!/usr/bin/env python3
"""Control design for the PCF. Reproduces every gain in src/fsw/config.hpp.

Usage: python3 tools/control_design.py

Design rules (docs/control_design.md):
  R1  Kq: rate damper raises short-period damping to zeta = 0.707.
  R2  Kp: the largest specified step (5 deg, SYS-001) uses half of the nose-up
      elevator travel from trim to the -45 deg limit; the other half is reserve.
  R3  Ki = Kp * wc / 10 (integrator zero a decade below the attitude-loop crossover).
  R4  Kp_d (Degraded, no rate damping): the largest gain for which the least-damped
      closed-loop mode is at least as damped as in Normal mode.
  R5  Degraded command band = 2 x the largest P-law command for a 5 deg step.
Checks, on the DISCRETE loop (100 Hz zero-order hold + actuator lag):
  gain margin >= 6 dB, phase margin >= 45 deg, all closed-loop poles inside |z| < 1.
"""
import numpy as np

# --- linear plant, CONOPS §6.3 (recomputed from the source data) ------------
m, Jy, S, c = 11.0, 1.135, 0.55, 0.18994
CLa, CLq, CLde = 5.61, 7.95, 0.13
Cma, Cmq, Cmde = -2.74, -38.21, -0.99
rho, V = 1.225, 25.0
qS = 0.5 * rho * V**2 * S
Za, Zq, Zde = -qS * CLa / (m * V), 1 - qS * CLq * c / (2 * m * V**2), -qS * CLde / (m * V)
k = qS * c / Jy
Ma, Mq, Mde = k * Cma, k * Cmq * c / (2 * V), k * Cmde

TAU = 0.016352          # actuator time constant, s (TBD register)
T = 0.01                # frame period, s (TBD register §2.1)
DE_TRIM = -0.1342703    # rad (CONOPS §5.2)
DE_MAX = np.radians(45)  # rad (TBD register)
STEP = np.radians(5)    # ref-step-max (SYS-001)

# states x = [alpha, q, theta, de_pos]; input u = de_cmd deviation from trim
A = np.array([[Za, Zq, 0, Zde], [Ma, Mq, 0, Mde], [0, 1, 0, 0], [0, 0, 0, -1 / TAU]])
B = np.array([[0.0], [0.0], [0.0], [1 / TAU]])


def expm(M):
    """Matrix exponential by scaling and squaring of a Taylor series."""
    n = max(0, int(np.ceil(np.log2(max(np.abs(M).sum(axis=1).max(), 1e-16)))) + 1)
    Ms, E, term = M / 2**n, np.eye(len(M)), np.eye(len(M))
    for i in range(1, 20):
        term = term @ Ms / i
        E = E + term
    for _ in range(n):
        E = E @ E
    return E


def discretize(A, B, T):
    n = len(A)
    Mx = np.zeros((n + 1, n + 1))
    Mx[:n, :n], Mx[:n, n:] = A, B
    E = expm(Mx * T)
    return E[:n, :n], E[:n, n:]


AD, BD = discretize(A, B, T)


def sp_zeta_rate_damper(kq):
    """Short-period damping with de = kq*q (no actuator lag), for rule R1."""
    a = np.array([[Za, Zq + Zde * kq], [Ma, Mq + Mde * kq]])
    ev = np.linalg.eigvals(a)
    return -ev[0].real / abs(ev[0])


def bisect(f, lo, hi, target, n=200):
    flo = f(lo) - target
    for _ in range(n):
        mid = 0.5 * (lo + hi)
        if (f(mid) - target) * flo > 0:
            lo = mid
        else:
            hi = mid
    return 0.5 * (lo + hi)


def closed_loop_matrix(kp, ki, kq):
    """Discrete closed loop, augmented state [x_k, I_{k-1}].

    Flight-software law (LLR-015/016, ignoring the limit): I_k = I_{k-1} + T*e_k,
    e_k = theta_ref - theta_k (theta_ref = 0 here), u_k = kq*q_k + kp*theta_k - ki*I_k.
    """
    K = np.array([0.0, kq, kp + ki * T, 0.0])
    Acl = np.zeros((5, 5))
    Acl[:4, :4] = AD + BD @ K[None, :]
    Acl[:4, 4] = (-ki * BD)[:, 0]
    Acl[4, :4] = [0.0, 0.0, -T, 0.0]
    Acl[4, 4] = 1.0
    return Acl


def poles(kp, ki, kq):
    """Closed-loop poles as continuous-equivalent s = ln(z)/T (integrator state dropped if ki = 0)."""
    Acl = closed_loop_matrix(kp, ki, kq)
    if ki == 0.0:
        Acl = Acl[:4, :4]
    z = np.linalg.eigvals(Acl)
    return z, np.log(z.astype(complex)) / T


def min_zeta(kp, ki, kq):
    _, s = poles(kp, ki, kq)
    osc = s[np.abs(s.imag) > 1e-6]
    return float(min(-osc.real / np.abs(osc)))


def loop_gain(kp, ki, kq, w):
    """Negative-feedback loop transfer broken at the elevator command."""
    Cq, Cth = np.array([[0, 1, 0, 0]]), np.array([[0, 0, 1, 0]])
    out = []
    for wi in w:
        z = np.exp(1j * wi * T)
        G = np.linalg.solve(z * np.eye(4) - AD, BD)
        c_theta = kp + ki * T * z / (z - 1)
        out.append(-(kq * (Cq @ G)[0, 0] + c_theta * (Cth @ G)[0, 0]))
    return np.array(out)


def margins(kp, ki, kq):
    w = np.logspace(-3, np.log10(np.pi / T * 0.999), 40000)
    L = loop_gain(kp, ki, kq, w)
    mag, ph = np.abs(L), np.degrees(np.unwrap(np.angle(L)))
    ic = np.where(np.diff(np.sign(mag - 1)))[0]
    ip = np.where(np.diff(np.sign(ph + 180)))[0]
    pm = 180 + ph[ic[-1]] if len(ic) else np.inf
    gm = -20 * np.log10(mag[ip[0]]) if len(ip) else np.inf
    return gm, pm, (w[ic[-1]] if len(ic) else np.nan)


def design():
    kq = bisect(sp_zeta_rate_damper, 0.0, 1.0, 0.707)                 # R1
    headroom = DE_MAX + DE_TRIM                                        # nose-up travel
    kp = 0.5 * headroom / STEP                                         # R2
    _, _, wc = margins(kp, 0.0, kq)
    ki = kp * wc / 10                                                  # R3
    zeta_normal = min_zeta(kp, ki, kq)
    kpd = bisect(lambda g: min_zeta(g, 0.0, 0.0), 0.05, 3.0, zeta_normal)  # R4
    band = 2 * kpd * STEP                                              # R5
    return dict(kq=kq, kp=kp, ki=ki, wc=wc, kpd=kpd, band=band, zeta_normal=zeta_normal)


if __name__ == "__main__":
    d = design()
    print(f"plant: Za={Za:.4f} Zq={Zq:.5f} Zde={Zde:.5f} Ma={Ma:.3f} Mq={Mq:.4f} Mde={Mde:.3f}")
    print(f"R1 Kq   = {d['kq']:.5f}   (rate-damper short-period zeta {sp_zeta_rate_damper(d['kq']):.4f})")
    print(f"R2 Kp   = {d['kp']:.5f}   (5 deg step -> {np.degrees(d['kp'] * STEP):.2f} deg of "
          f"{np.degrees(DE_MAX + DE_TRIM):.2f} deg nose-up travel)")
    print(f"R3 Ki   = {d['ki']:.5f}   (P+D loop crossover wc = {d['wc']:.4f} rad/s)")
    print(f"R4 Kp_d = {d['kpd']:.5f}   (Degraded min zeta = Normal min zeta = {d['zeta_normal']:.4f})")
    print(f"R5 band = {d['band']:.5f} rad ({np.degrees(d['band']):.2f} deg) about trim")
    for name, g in (("Normal", (d['kp'], d['ki'], d['kq'])), ("Degraded", (d['kpd'], 0.0, 0.0))):
        gm, pm, wcx = margins(*g)
        z, s = poles(*g)
        ok = gm >= 6 and pm >= 45 and max(abs(z)) < 1
        print(f"{name:8s}: GM {gm:6.2f} dB  PM {pm:6.2f} deg  wc {wcx:6.3f} rad/s  "
              f"max|z| {max(abs(z)):.5f}  min zeta {min_zeta(*g):.4f}  -> {'PASS' if ok else 'FAIL'}")
        print(f"          poles s = {np.array2string(np.sort_complex(s), precision=3)}")
