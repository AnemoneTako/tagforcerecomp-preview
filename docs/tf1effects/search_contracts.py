"""Search the existing reviewed function proposals without changing their evidence status."""
import argparse
import csv
from pathlib import Path

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("query", help="Address, proposed name, area or contract text")
    args = parser.parse_args()
    query = args.query.casefold().removeprefix("0x")
    with Path(__file__).with_name("proposed_functions.csv").open(encoding="utf-8-sig", newline="") as source:
        for row in csv.DictReader(source):
            if any(query in (value or "").casefold() for value in row.values()):
                print(f'{row["Address"]} | {row["Area"]} | {row["Name"]}')
                print(row["What it does (plain English)"])
                print("Limitations:", row["Watch out"], end="\n\n")

if __name__ == "__main__":
    main()
