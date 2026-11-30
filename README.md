# G4HP

## Repository Structure

* **g4hp.cc**: The main code. This is the Geant4 thin-target simulation that stores the kinematics of particle production in inelastic interactions.

* **ana/**: The directory containing the analysis macros.

  * **CreateYields.C**: Calculates yields from G4HP ntuples. Currently configured for proton + C hadron production.

  * **CreateInvXS.C**: Calculates invariant cross sections from the CreateYields.C output.

  * **CreateMult.C**: Calculates multiplicities from G4HP ntuples. Currently configured for charged pion + C hadron production.

  * **functions.cxx**: A set of auxiliary functions used to calculate the average invariant cross sections, as well as xF and pT.

## Example Ntuples
Some example G4HP ntuples for p+C at 31, 60, and 120 GeV are publicly available here:

* **CERNBox G4HP p+C Ntuples**: https://cernbox.cern.ch/s/bHhuQFJv9SN4S37

## Building and Running the Code
g4hp builds in the conda environment initialized using janus-flux/env/environment.yml of the janus-flux repository.

From janus-flux root, create and activate the environment:
```text
conda env create -f env/environment.yml
conda activate janus-flux
```
From g4hp/:
```text
cmake -S . -B build
cmake --build build -j4
```
(Legacy build on CVMFS: source setup_g4hp_cvmfs.sh)

### Running an example
Once compiled, you can run an example simulation (from g4hp/)
```text
./build/g4hp -t C -p proton -e 119.065 -l FTFP_BERT -n 10000 -y
```
Note: -e is the kinetic energy; setting it to 119.065 gives p = 120 GeV/c. -y skips the confirmation prompt.

### Lund string-fragmentation overrides
FTF fragments all strings with one `G4LundStringFragmentation`, shared through Geant4's hadronic interaction
registry. These options change its parameters after `/run/initialize` and before the first event, without modifying
Geant4 (janus-flux decision 0019):
```text
--lund-strange P         P(s sbar) per string break (Geant4 11.4.3 default 0.12)
--lund-diquark P         P(qq qqbar) per string break (default 0.07)
--lund-diquark-break P   P(qq -> h + qq') (default 0.3)
```
Each takes a probability in [0, 1). The values are recorded in the `setup` tree (`lund_strange`, `lund_diquark`,
`lund_diquark_break`; -1 = not overridden). They act only where the physics list uses FTF; a non-FTF list prints a
warning. Example: `./build/g4hp -t C -p proton -e 119.065 -n 10000 -y --lund-strange 0.16`.

### Bertini Fermi-momentum scale
```text
--bertini-fermi-scale F  factor on the Fermi momentum of every zone of Bertini's nuclear model (0.5-2; default 1)
```
Bertini sets each zone's Fermi momentum as p_F = F_B rho^(1/3) and its well depth as p_F^2/2m + binding. The option
multiplies F_B (default 1.932) by F, through Geant4's `G4NUCMODEL_FERMI_SCALE` (set before the physics is built; the
run stops if Geant4 does not take it). It changes the width of quasi-elastic peaks, Fermi motion and Pauli blocking in
Bertini, not the cross sections (janus-flux decision 0022: F ~ 1.35 matches Chrien et al. 1980 p + C at 800 MeV).
The `setup` tree records `bertini_fermi_scale` (F; -1 = not set) and `bertini_fermi_momentum_param` (F_B as used).

### Output
The file created is written to g4hp_root_files/ created in the directory you run the command from (here g4hp/g4hp_root_files/).
To write it elsewhere, use `-k <dir>` or set the environment variable G4HP_ROOTDIR.
```text
<particle>_<energy>_<target>_<physicslist>_<run>.root
```
(The example file would be: proton_119.065_C_FTFP_BERT_1.root)

