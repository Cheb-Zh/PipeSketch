import matplotlib.pyplot as plt

plt.rcParams.update(
    {
        "figure.figsize": (6, 4),
        "legend.frameon": False,
        "legend.fontsize": 23,
        "legend.borderaxespad": 0.1,
        "legend.columnspacing": 0.2,
        "legend.handletextpad": 0.1,
        "axes.labelsize": 26,
        "xtick.labelsize": 26,
        "ytick.labelsize": 26,
        "axes.xmargin": 0,
        "axes.ymargin": 0,
        "axes.grid": True,
        "grid.linestyle": "--",
        "grid.linewidth": 0.5,
        "grid.alpha": 0.6,
    }
)
colors = plt.cm.tab10.colors


markers = ["x", "o", "v", "p", "s", "h", "*"]
uniflled_markers = ["x"]
num_markers = len(markers)
marker_size = 10
color_alpha_bar_plot = 0.7

hatches = [
    "//",
    "x||",
    "--",
    "xx",
    "|||",
    "--\\\\",
    "+/",
]

linestyles = [
    "-",
    "--",
    ":",
    "-.",
]


pipesketch_color = colors[0]
dancingq_color = colors[1]
sppifo_color = colors[2]
pifo_color = colors[3]
fifo_color = "gray"
dctcp_color = colors[4]

pipesketch_marker = markers[0]
dancingq_marker = markers[1]
sppifo_marker = markers[2]
fifo_marker = markers[3]
pifo_marker = markers[4]
dctcp_marker = markers[5]

pipesketch_hatch = hatches[0]
dancingq_hatch = hatches[1]
sppifo_hatch = hatches[2]
fifo_hatch = hatches[3]
pifo_hatch = hatches[4]
dctcp_hatch = hatches[5]
