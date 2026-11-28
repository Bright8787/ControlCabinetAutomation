def _line_intersection(p1, d1, p2, d2):
    """Midpoint of the closest points of two 3D lines (None if parallel)."""
    if np.linalg.norm(np.cross(d1, d2)) < 1e-6:
        return None
    w = p1 - p2
    A = np.array([[d1 @ d1, -d1 @ d2], [d1 @ d2, -d2 @ d2]])
    s, t = np.linalg.solve(A, [-(w @ d1), -(w @ d2)])
    return ((p1 + s * d1) + (p2 + t * d2)) / 2


def _end_tip(path, i_from, i_to, dia):
    """The one point between a wire end and its nearest bend that is farthest
    from the straight chord (the rise into the terminal). [] if it is straight."""
    lo, hi = sorted((i_from, i_to))
    seg = path[lo:hi + 1]
    d = _seg_dist(seg, seg[0], seg[-1])
    return [seg[int(np.argmax(d))]] if d.max() > dia / 2 else []


def bend_waypoints(path, dia, max_bend_radius=None, min_turn_deg=20.0,
                   leg_fit_len=None, mode="corner"):
    """Exactly one waypoint per bend, however large its radius.

    1) smooth + resample the axis path (spline, every dia/2),
    2) mark samples where the tangent turns faster than a bend of radius
       max_bend_radius would (over a window of +-2 dia),
    3) each contiguous run of marked samples is ONE bend; runs that turn less
       than min_turn_deg in total (slightly sagging legs, noise) are ignored,
    4) per bend, fit straight lines to the legs on both sides and use
         mode='corner': their intersection (legs stay exact, point is off the
                        wire on rounded bends)
         mode='apex':   the wire point nearest to that intersection
    5) between each wire end and its nearest bend keep exactly one point:
       the tip of the rise into the terminal.
    Layout: start, tip, bend, bend, ..., tip, end."""
    step = dia / 2
    max_bend_radius = max_bend_radius or 20 * dia
    leg_fit_len = leg_fit_len or 6 * dia
    P, T, _ = resample(path, step, sigma=0.1 * dia)
    n = len(P)

    # 2) turning angle over a centred window
    w = max(1, int(round(2 * dia / step)))
    i0 = np.clip(np.arange(n) - w, 0, n - 1)
    i1 = np.clip(np.arange(n) + w, 0, n - 1)
    turn = np.arccos(np.clip(np.sum(T[i0] * T[i1], axis=1), -1, 1))
    bending = turn > (i1 - i0) * step / max_bend_radius

    # 3) contiguous runs = bends
    edges = np.diff(np.r_[0, bending.astype(int), 0])
    starts, ends = np.where(edges == 1)[0], np.where(edges == -1)[0] - 1

    # 4) one point per bend
    m = int(round(leg_fit_len / step))
    tree = cKDTree(P)
    bends = []
    for s, e in zip(starts, ends):
        a = P[max(0, s - m):s + 1]                   # leg before the bend
        b = P[e:min(n, e + m + 1)]                   # leg after the bend
        if len(a) < 3 or len(b) < 3:
            continue                                  # bend touches a wire end
        (p1, d1), (p2, d2) = _fit_line(a), _fit_line(b)
        if d1 @ (a[-1] - a[0]) < 0:
            d1 = -d1
        if d2 @ (b[-1] - b[0]) < 0:
            d2 = -d2
        if np.degrees(np.arccos(np.clip(d1 @ d2, -1, 1))) < min_turn_deg:
            continue
        q = _line_intersection(p1, d1, p2, d2)
        if q is None:
            q = P[(s + e) // 2]
        elif mode == "apex":
            q = P[tree.query(q)[1]]
        bends.append(q)

    # 5) start / end with their terminal rise
    if not bends:
        return np.array([path[0], path[-1]]), ["start", "end"]
    tree_raw = cKDTree(path)
    j_first = tree_raw.query(bends[0])[1]
    j_last = tree_raw.query(bends[-1])[1]
    head = _end_tip(path, 0, j_first, dia)
    tail = _end_tip(path, j_last, len(path) - 1, dia)
    out = [path[0]] + head + bends + tail + [path[-1]]
    kind = ["start"] + ["tip"] * len(head) + [mode] * len(bends) + ["tip"] * len(tail) + ["end"]
    return np.array(out), kind
