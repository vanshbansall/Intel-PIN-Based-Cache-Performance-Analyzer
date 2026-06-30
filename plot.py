import matplotlib.pyplot as plt

functions = [
    "matrixMultiply",
    "matrixTranspose",
    "sequentialTraversal",
    "linkedListTraversal"
]

l1 = [0.491589, 3.0595, 0.156257, 6.25008]
spatial = [78.555, 38.2939, 67.5, 18.7499]
temporal = [78.5719, 87.2354, 87.5, 93.7498]

plt.figure(figsize=(8,5))
plt.bar(functions, l1)
plt.title("L1 Miss Rate Comparison")
plt.ylabel("L1 Miss Rate (%)")
plt.xticks(rotation=15)
plt.tight_layout()
plt.savefig("l1_miss_rate.png")

plt.figure(figsize=(8,5))
plt.bar(functions, spatial)
plt.title("Spatial Locality Comparison")
plt.ylabel("Spatial Locality (%)")
plt.xticks(rotation=15)
plt.tight_layout()
plt.savefig("spatial_locality.png")

plt.figure(figsize=(8,5))
plt.bar(functions, temporal)
plt.title("Temporal Locality Comparison")
plt.ylabel("Temporal Locality (%)")
plt.xticks(rotation=15)
plt.tight_layout()
plt.savefig("temporal_locality.png")

print("Graphs generated successfully")
