import networkx as nx
import osmnx as ox
import sys

# 1. Cargar el archivo .osm descargado
# network_type puede ser 'drive' (coches), 'walk' (peatones), 'bike' o 'all'
G = ox.graph_from_xml(sys.argv[1], simplify=True)

# 2. Mapear los IDs largos de OSM a enteros consecutivos (1, 2, ..., N)
mapeo_nodos = {nodo: i + 1 for i, nodo in enumerate(G.nodes())}

# 3. Extraer aristas (en OSM puede haber calles paralelas, nos quedamos con la más corta)
aristas = []
for u, v, data in G.edges(data=True):
  u_id = mapeo_nodos[u]
  v_id = mapeo_nodos[v]
  # Usamos la longitud en metros como peso (redondeada a entero, estándar en DIMACS)
  peso = int(round(data.get("length", 1)))
  aristas.append((u_id, v_id, peso))

# 4. Escribir en formato DIMACS (variante Shortest Path / grafos ponderados)
with open("mapa.dimacs", "w") as f:
  f.write("c Red vial extraida de OpenStreetMap\n")
  f.write("c Formato: a <origen> <destino> <distancia_metros>\n")
  f.write(f"p sp {len(mapeo_nodos)} {len(aristas)}\n")

  for u, v, peso in aristas:
    f.write(f"a {u} {v} {peso}\n")

print(
    f"Listo: {len(mapeo_nodos)} nodos y {len(aristas)} aristas exportadas."
)
