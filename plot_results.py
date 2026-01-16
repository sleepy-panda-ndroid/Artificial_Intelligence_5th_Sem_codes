import pandas as pd
import matplotlib.pyplot as plt

datasets = ['iris', 'adult']
criteria = ['IG', 'IGR', 'NWIG']
metrics = ['AvgAccuracy', 'AvgNodes', 'AvgTreeDepth']
y_labels = ['Average Accuracy', 'Average Number of Nodes', 'Average Tree Depth']

for dataset in datasets:
    plt.figure(figsize=(18, 5))
    
    for i, metric in enumerate(metrics):
        plt.subplot(1, 3, i + 1)
        
        for criterion in criteria:
            filename = f"results_{dataset}_{criterion}.csv"
            df = pd.read_csv(filename)
            plt.plot(df['MaxDepth'], df[metric], label=criterion, marker='o')
        
        plt.title(f"{dataset.capitalize()}: {y_labels[i]} vs MaxDepth")
        plt.xlabel("MaxDepth")
        plt.ylabel(y_labels[i])
        plt.grid(True)
        plt.legend()

    plt.tight_layout()
    plt.savefig(f"{dataset}_plots.png")
    plt.show()
