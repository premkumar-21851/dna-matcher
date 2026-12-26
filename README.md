# DNA Sequence Matcher
1. Save your C program as `backend/dna_matcher.c` and apply the fix: in `build_suffix_array`
   change `malloc((n + 2) * sizeof(int))` for `count` to `malloc((n + 5) * sizeof(int))`.
2. `pip install flask` (needs `gcc`)
3. `cd backend && python app.py` -> open http://localhost:5000
Test: reference AGCTAGCTCGGTTT, E AGCT -> [0, 4]; A CGGA 1 -> [8]; total 3.
