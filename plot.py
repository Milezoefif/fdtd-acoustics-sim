import numpy as np
import matplotlib.pyplot as plt

xaxis = []
yaxis = []
i = 0
with open("pressures.txt", "r") as file:
    for line in file:
        val = float(line)
        if i == 0:
            xaxis.append(val)
            i = 1
        elif i == 1:
            yaxis.append(val)
            i = 0

plt.plot(xaxis, yaxis)
plt.show()