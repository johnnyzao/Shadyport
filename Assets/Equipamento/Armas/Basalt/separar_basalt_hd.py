"""Basalt · acha o tambor e a manivela na malha HD, que o Tripo entrega fundidos na caixa.

Corre no Python do sistema (precisa de scipy), chamado pelo acabamento_basalt_hd.py:
    python separar_basalt_hd.py <malha.npz> <pecas.npz>
Cada peça sai por corte mínimo: o contorno segue os vincos côncavos da superfície, e não um plano que deixaria
dentes. Coordenadas em cm, cano em +X, esquerda da arma em +Y, origem na palma.
"""
import sys
import numpy as np
from scipy.sparse import coo_matrix, csr_matrix
from scipy.sparse.csgraph import breadth_first_order, connected_components, maximum_flow

data = np.load(sys.argv[1])
v, f = data['v'].astype(float), data['f']
count = len(f)
corner = v[f]
x, y, z = corner.mean(1).T
centre = corner.mean(1)
normal = np.cross(corner[:, 1] - corner[:, 0], corner[:, 2] - corner[:, 0])
edges = np.sort(np.vstack([f[:, [0, 1]], f[:, [1, 2]], f[:, [2, 0]]]), 1)
owner = np.tile(np.arange(count), 3)
order = np.lexsort((edges[:, 1], edges[:, 0]))
edges, owner = edges[order], owner[order]
assert (edges[::2] == edges[1::2]).all()   # malha fechada: cada aresta tem duas faces
a, b, edges = owner[::2], owner[1::2], edges[::2]
length = np.linalg.norm(v[edges[:, 0]] - v[edges[:, 1]], axis=1)
near = coo_matrix((np.ones(2 * len(a)), (np.r_[a, b], np.r_[b, a])), shape=(count, count)).tocsr()
for _ in range(4): normal = normal + near @ normal   # alisa as normais em cerca de 2 mm
normal /= np.linalg.norm(normal, axis=1)[:, None] + 1e-12
step = centre[b] - centre[a]
hollow = -((normal[b] - normal[a]) * step).sum(1) / (np.linalg.norm(step, axis=1) ** 2 + 1e-9)   # > 0 num vinco côncavo
cost = np.clip(length * np.exp(-np.clip(hollow, -.5, 4.) * 1.6) * 2e5, 1, 2 ** 29).astype(np.int64)


def part(name, inside, outside):
    assert not (inside & outside).any()
    free = ~(inside | outside)
    node = np.empty(count, int)
    node[free] = np.arange(free.sum()) + 2
    node[inside], node[outside] = 0, 1
    p, q = node[a], node[b]
    keep = p != q
    size = free.sum() + 2
    graph = coo_matrix((np.r_[cost[keep], cost[keep]], (np.r_[p[keep], q[keep]], np.r_[q[keep], p[keep]])), shape=(size, size)).tocsr()
    graph = csr_matrix((np.minimum(graph.data, 2 ** 30).astype(np.int32), graph.indices.astype(np.int32),
                        graph.indptr.astype(np.int32)), shape=(size, size))
    left = graph - maximum_flow(graph, 0, 1).flow
    left.data[left.data <= 0] = 0
    left.eliminate_zeros()
    reached = np.zeros(size, bool)
    reached[breadth_first_order(left, 0, return_predecessors=False)] = True
    mine = reached[node]
    rim = edges[mine[a] != mine[b]]
    ids, where = np.unique(rim, return_inverse=True)
    where = where.reshape(-1, 2)
    rings = connected_components(coo_matrix((np.ones(len(where)), (where[:, 0], where[:, 1])), shape=(len(ids),) * 2))[0]
    assert rings == 1 and (np.bincount(where.ravel()) == 2).all(), f'{name}: {rings} anéis'
    box = v[np.unique(f[mine])]
    print('BASALT_PART', name, 'faces', mine.sum(), 'rim', len(ids), 'box', box.min(0).round(2).tolist(), box.max(0).round(2).tolist())
    return mine


front, back = 22.8 - .2 * z, 14. - .2 * z   # faces do tambor, inclinadas
drum = part('drum', ((z < -1.) & (x > 13.2)) | ((abs(y) > 4.5) & (x > back - .9) & (x < front + .6) & (z < 5.)),
            (z > 7.2) | ((x < 12.4) & (z > -.7)) | ((x > front + .9) & (z > 4.6)))
handle = part('handle', (y > 3.7) & (x > 29.5) & (x < 34.) & (z > 12.5), (y < 2.3) | (x < 29.8) | (x > 34.) | (z < 12.6) | (z > 15.3))
np.savez_compressed(sys.argv[2], drum=drum, handle=handle)
