#!/usr/bin/env python3
import argparse
import pandas as pd
import matplotlib.pyplot as plt

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--csv", required=True, help="Path to zipf.csv")
    ap.add_argument("--out", default="zipf_plot.png", help="Output image")
    ap.add_argument("--max-rank", type=int, default=50000, help="Max rank to plot (reduce for huge corpora)")
    args = ap.parse_args()

    df = pd.read_csv(args.csv)
    df = df[df["rank"] <= args.max_rank].copy()

    plt.figure()
    plt.loglog(df["rank"], df["freq"], label="freq")
    plt.loglog(df["rank"], df["zipf_pred"], label="zipf_pred")
    plt.xlabel("rank")
    plt.ylabel("frequency")
    plt.title("Zipf law: observed vs prediction")
    plt.legend()
    plt.savefig(args.out, dpi=200, bbox_inches="tight")
    print(f"Saved: {args.out}")

if __name__ == "__main__":
    main()
