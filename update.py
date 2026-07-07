import sys
import requests

if len(sys.argv) < 2:
    print("Usage: python update.py <brew_id>")
    print("Example: python update.py 1")
    sys.exit(1)

brew_id = sys.argv[1]

print(f"\n=== Updating Brew #{brew_id} ===")
tds    = float(input("TDS reading (%): "))
output = float(input("Liquid output weight (g): "))
dose   = input("Coffee dose weight (g) [press Enter for 10.0]: ").strip()
dose   = float(dose) if dose else 10.0
notes  = input("Notes (optional, press Enter to skip): ").strip()

payload = {
    "tds_pct": tds,
    "output_weight_g": output,
    "coffee_dose_g": dose,
    "notes": notes
}

try:
    r = requests.post(f"http://127.0.0.1:5000/update/{brew_id}", json=payload)
    data = r.json()
    yield_ = data.get("extraction_yield", "?")
    print(f"\nBrew #{brew_id} updated!")
    print(f"  TDS:              {tds}%")
    print(f"  Output:           {output}g")
    print(f"  Dose:             {dose}g")
    print(f"  Extraction yield: {yield_}%")
    print("")
    if yield_ and isinstance(yield_, float):
        if 18 <= yield_ <= 22:
            print("  SCA verdict: GOLDEN CUP (18-22%) ✓")
        elif yield_ < 18:
            print("  SCA verdict: Underextracted (< 18%)")
        else:
            print("  SCA verdict: Overextracted (> 22%)")
except Exception as e:
    print(f"\nError: {e}")
    print("Is server.py running in the other PowerShell window?")