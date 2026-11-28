#!/usr/bin/env python3
"""
Extract wire centerlines from a triangulated wire mesh (STL / OBJ / PLY / GLB / STEP*).

Idea: a routed wire is a triangulated tube. For every surface point, shoot a
ray inward along -normal; it hits the opposite wall at distance d = diameter.
The midpoint  v - n*d/2  lies on the tube axis. Those axis points are then
downsampled, ordered (minimum spanning tree -> longest path), fitted with a
B-spline and resampled at a fixed arc-length step, with tangents.

Outputs:
  centerlines.csv  dense centerline (every --step) with unit tangents.
                   Works for any wire shape: straight, rounded, free-form.
  waypoints.csv    the route reduced to its direction changes, with a type:
                     corner  sharp bend (radius <= 3 wire diameters); the
                             point is the intersection of the two legs
                     curve   rounded bend / curved section; the point lies
                             on the wire. Curved stretches give a polyline
                             that stays within 1 diameter of the wire.
                   plus the estimated bend radius at each interior point.

Usage:
    python wire_centerlines.py wires.stl --step 5 --out centerlines.csv
    python wire_centerlines.py cabinet.glb --name-filter wire

Install:
    pip install "trimesh[easy]" scipy networkx
    (* STEP loading needs:  pip install cascadio  — or convert to STL in FreeCAD)

Units: whatever the file uses (CAD exports are usually mm).
"""
import argparse
import csv

import networkx as nx
import numpy as np
import trimesh
from scipy.interpolate import splev, splprep
from scipy.spatial import cKDTree


# ---------------------------------------------------------------- loading
def load_wire_meshes(path, min_faces=50):
    """Return list of (wire_id, mesh) in world coordinates."""
    loaded = trimesh.load(path)
    print(loaded)
    parts = []
    if isinstance(loaded, trimesh.Scene):
        for node in loaded.graph.nodes_geometry:
            T, gname = loaded.graph[node]
            m = loaded.geometry[gname].copy()
            m.apply_transform(T)
            parts.append((str(node), m))
    else:
        parts.append(("mesh", loaded))

    wires = []
    for name, m in parts:
        print(name)
        m.merge_vertices()          # flat-shaded exports duplicate vertices
        comps = m.split(only_watertight=False)
        # print(m.vertices)              # (N, 3) array of x, y, z points
        # print(m.faces)                 # (M, 3) array of vertex indices per triangle
        # print(m.bounds)                # [[xmin, ymin, zmin], [xmax, ymax, zmax]]
        # print(m.extents)               # size along x, y, z
        # print(m.centroid)              # center point
        # print(m.area, m.is_watertight)

        for i, c in enumerate(comps):
            if len(c.faces) < min_faces:
                continue
            wid = name if len(comps) == 1 else f"{name}_{i}"
            wires.append((wid, c))

    return wires


# ---------------------------------------------------------------- axis points
def _cast_inward(m, v, n):
    origins = v - n * 1e-4          # start just inside the wall (avoid self-hit)
    locs, ray_idx, _ = m.ray.intersects_location(origins, -n, multiple_hits=False)
    d = np.linalg.norm(locs - v[ray_idx], axis=1)
    return v[ray_idx] - n[ray_idx] * (d[:, None] / 2.0), d


def axis_points(m, max_samples=200_000):
    """Collapse tube surface onto its axis via inward ray casting.

    CAD tessellation only puts vertices at the ends of straight runs, so the
    surface is sampled densely (not just the vertices) before casting rays.
    """
    m.fix_normals()
    # Open tubes (CAD wires usually have no end caps) can't be oriented
    # reliably, and some exports have inward normals. Pick the side where
    # the rays actually hit the opposite wall.
    vn = m.vertex_normals
    _, d_in = _cast_inward(m, m.vertices, vn)
    _, d_out = _cast_inward(m, m.vertices, -vn)
    sign = 1.0 if len(d_in) >= len(d_out) else -1.0
    d0 = d_in if sign > 0 else d_out
    if len(d0) == 0:
        raise ValueError("no ray hit the opposite wall - not a tube?")
    # pass 1: rough diameter from the vertices
    dia = np.median(d0)
    # pass 2: dense surface samples, ~ every dia/4
    n_samp = int(min(max_samples, max(2000, m.area / (0.25 * dia) ** 2)))
    pts, fidx = trimesh.sample.sample_surface(m, n_samp, seed=0)  # reproducible
    centers, d = _cast_inward(m, pts, sign * m.face_normals[fidx])

    # rays from end caps / bad normals travel along the tube -> huge d. Drop them.
    dia = np.median(d)
    keep = (d > 0.5 * dia) & (d < 1.5 * dia)
    return centers[keep], dia


# ---------------------------------------------------------------- ordering
def order_points(p, grid):
    """Voxel-downsample, build graph, return points along the longest path."""
    keys = np.floor(p / grid).astype(np.int64)
    _, inv = np.unique(keys, axis=0, return_inverse=True)
    inv = inv.ravel()
    q = np.zeros((inv.max() + 1, 3))
    np.add.at(q, inv, p)
    q /= np.bincount(inv)[:, None]

    pairs = cKDTree(q).query_pairs(r=3 * grid, output_type="ndarray")
    w = np.linalg.norm(q[pairs[:, 0]] - q[pairs[:, 1]], axis=1)
    G = nx.Graph()
    G.add_weighted_edges_from(zip(pairs[:, 0], pairs[:, 1], w))
    G = G.subgraph(max(nx.connected_components(G), key=len))

    T = nx.minimum_spanning_tree(G)
    a = next(iter(T.nodes))
    dist = nx.single_source_dijkstra_path_length(T, a)
    b = max(dist, key=dist.get)                      # one end of the wire
    dist, paths = nx.single_source_dijkstra(T, b)
    c = max(dist, key=dist.get)                      # other end
    return q[paths[c]]

# ---------------------------------------------------------------- waypoints
def rdp(points, eps):
    """Ramer-Douglas-Peucker: keep only points where the route changes direction."""
    keep = np.zeros(len(points), bool)
    keep[[0, -1]] = True
    stack = [(0, len(points) - 1)]
    while stack:
        i, j = stack.pop()
        a, b = points[i], points[j]
        ab = b - a
        L = np.linalg.norm(ab)
        seg = points[i + 1:j]
        if len(seg) == 0:
            continue
        if L < 1e-9:
            d = np.linalg.norm(seg - a, axis=1)
        else:
            d = np.linalg.norm(np.cross(seg - a, ab / L), axis=1)
        k = int(np.argmax(d))
        if d[k] > eps:
            keep[i + 1 + k] = True
            stack += [(i, i + 1 + k), (i + 1 + k, j)]
    return points[keep], np.where(keep)[0]


def _fit_line(pts):
    c = pts.mean(axis=0)
    d = np.linalg.svd(pts - c)[2][0]
    return c, d


def _seg_dist(p, a, b):
    """Distance from points p to segment a-b."""
    ab = b - a
    t = np.clip(((p - a) @ ab) / (ab @ ab + 1e-12), 0, 1)
    return np.linalg.norm(p - (a + t[:, None] * ab), axis=1)


def _refine_corners(path, idx, dia, sharp_radius=3.0):
    """Return waypoints, their type and estimated bend radius for the RDP
    indices `idx`.

    For each interior point, straight lines are fitted to the two adjacent
    legs (ignoring 2 diameters around the bend) and intersected. A circular
    bend of radius r that turns by theta passes the intersection at a distance
    r * (1/cos(theta/2) - 1), so the measured gap gives the bend radius.
      r <= sharp_radius * dia  -> 'corner': the leg intersection is used
                                  (true sharp corner, as in cabinet routing)
      larger r                 -> 'curve':  the intersection would lie off
                                  the wire, so the wire point nearest to it
                                  is used (large-radius bend, S-curve, ...)"""
    tree = cKDTree(path)
    out, kind, rad = [path[0]], ["start"], [np.nan]
    margin = 2 * dia                                # ignore points near the corner
    for k in range(1, len(idx) - 1):
        a = path[idx[k - 1]:idx[k] + 1]
        b = path[idx[k]:idx[k + 1] + 1]
        a = a[np.linalg.norm(a - path[idx[k]], axis=1) > margin]
        b = b[np.linalg.norm(b - path[idx[k]], axis=1) > margin]
        q = None
        if len(a) >= 3 and len(b) >= 3:
            (p1, d1), (p2, d2) = _fit_line(a), _fit_line(b)
            if d1 @ (a[-1] - a[0]) < 0:             # orient along the path
                d1 = -d1
            if d2 @ (b[-1] - b[0]) < 0:
                d2 = -d2
            theta = np.arccos(np.clip(d1 @ d2, -1, 1))
            if np.linalg.norm(np.cross(d1, d2)) > 1e-6:
                # closest points between the two lines
                w = p1 - p2
                A = np.array([[d1 @ d1, -d1 @ d2], [d1 @ d2, -d2 @ d2]])
                s, t = np.linalg.solve(A, [-(w @ d1), -(w @ d2)])
                q = ((p1 + s * d1) + (p2 + t * d2)) / 2
        if q is None:                               # legs too short / parallel
            out.append(path[idx[k]]); kind.append("curve"); rad.append(np.nan)
            continue
        gap, j = tree.query(q)
        r = gap / (1 / np.cos(theta / 2) - 1) if theta > 1e-3 else np.inf
        if r <= sharp_radius * dia:
            out.append(q); kind.append("corner")
        else:
            out.append(path[j]); kind.append("curve")
        rad.append(r)
    out.append(path[-1]); kind.append("end"); rad.append(np.nan)
    return np.array(out), kind, np.array(rad)


def _can_drop(path, idx, k, eps):
    """True if removing waypoint idx[k] keeps the path within eps of the
    straight segment between its neighbours (so nothing real is lost)."""
    i, j = idx[k - 1], idx[k + 1]
    return _seg_dist(path[i:j + 1], path[i], path[j]).max() <= eps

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
    
def corner_waypoints(path, dia, return_kind=False):
    """Waypoints at direction changes (RDP), sharpened only where the bend is
    really sharp.

    eps = 1 diameter: real direction changes deviate far more than that,
    axis-point noise stays below it. Two clean-up rules handle split bends
    (a rounded bend or a mesh hole producing two points for one bend):
      - a waypoint where the route turns by less than 45 degrees is dropped,
      - two interior waypoints closer than 2 diameters are merged,
    but only if the path still stays within eps of the remaining polyline.
    That guard keeps the points on genuinely curved wires, where every
    waypoint turns only a little."""
    eps = dia
    _, idx = rdp(path, eps=eps)
    idx = list(idx)
    min_turn = np.radians(45)
    while True:
        out, kind, rad = _refine_corners(path, idx, dia)
        changed = False
        turns = []
        for k in range(1, len(out) - 1):
            u, v = out[k] - out[k - 1], out[k + 1] - out[k]
            c = u @ v / (np.linalg.norm(u) * np.linalg.norm(v) + 1e-12)
            turns.append((np.arccos(np.clip(c, -1, 1)), k))
        for ang, k in sorted(turns):
            if ang >= min_turn:
                break
            if _can_drop(path, idx, k, eps):
                del idx[k]; changed = True
                break
        if not changed:
            for k in range(1, len(idx) - 2):        # interior pairs only
                if np.linalg.norm(out[k] - out[k + 1]) < 2 * dia:
                    trial = idx[:k] + [(idx[k] + idx[k + 1]) // 2] + idx[k + 2:]
                    if _can_drop(path, idx[:k + 1] + idx[k + 2:], k, eps) or \
                       _can_drop(path, idx, k, eps) or _can_drop(path, idx, k + 1, eps):
                        idx = trial; changed = True
                        break
        if not changed:
            return (out, kind, rad) if return_kind else out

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
# ---------------------------------------------------------------- spline
def resample(path, step, sigma):
    """Smoothing B-spline through ordered points, resampled every `step`."""
    tck, _ = splprep(path.T, s=len(path) * sigma ** 2, k=3)
    u = np.linspace(0, 1, max(500, 10 * len(path)))
    dense = np.array(splev(u, tck)).T
    s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(dense, axis=0), axis=1))]
    L = s[-1]
    us = np.interp(np.linspace(0, L, max(2, int(np.ceil(L / step)) + 1)), s, u)
    P = np.array(splev(us, tck)).T
    Tg = np.array(splev(us, tck, der=1)).T
    Tg /= np.linalg.norm(Tg, axis=1, keepdims=True)
    return P, Tg, L

# ---------------------------------------------------------------- External function
def computePathFromSTL(stl_path, step = 10):

    # 1) every piece -> ordered axis path
    pieces = []
    for wid, m in load_wire_meshes(stl_path):
        try:
            pts, dia = axis_points(m)
            path = order_points(pts, grid=dia / 2)
        except Exception as e:  # noqa: BLE001 - report and continue with next piece
            print(f"{wid}: failed ({e})")
            continue
        if len(path) < 4:
            print(f"{wid}: too few axis points, skipped")
            continue
        pieces.append((wid, path, dia))

    if not pieces:
        raise RuntimeError(f"no usable wire found in {stl_file}")

    print(pieces)
    print(len(pieces))

    # 3) centerline + waypoints 
    rows, wrows = [], []
    for wid, path, dia in pieces:
        W, K = bend_waypoints(path, dia, mode="corner")
        print(f"   {len(W)} waypoints")
        for i, p in enumerate(W):
            wrows.append([i, *np.round(p, 3)])

        # W, K, BR = corner_waypoints(path, dia, return_kind=True)
        # print(f"   {len(W)} waypoints: {' '.join(K)}")
        # for i, (p, kd, br) in enumerate(zip(W, K, BR)):
        #     wrows.append([i, *np.round(p, 3)])      

    return wrows # [idx , x , y , z]



# ---------------------------------------------------------------- main
def main():
            path = '/root/ros2_ws/ControlCabinetAutomation/src/stl_path_planner/meshes_route/Route3.stl'
            rows = computePathFromSTL(path)          # [idx, x, y, z]
            points = np.array([row[1:4] for row in rows], dtype=float)
            if len(points) < 2:
                raise ValueError(f'only {len(points)} waypoint(s) found')


if __name__ == "__main__":
    main()
