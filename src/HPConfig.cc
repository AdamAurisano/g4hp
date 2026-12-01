#include "HPConfig.hh"
#include "HPTargets.hh"
#include "G4HadronicParameters.hh"
#include "G4CascadeParameters.hh"
#include <iostream>
#include <cstdlib>
#include <string>

HPConfig :: HPConfig (int argc, char **argv) : 
  physicsList("FTFP_BERT"), nEvents("100000"), runNumber("1"), isConfirmed(false),
  lundStrange(-1), lundDiquark(-1), lundDiquarkBreak(-1), bertiniFermiScale(-1)
{
  if (argc == 1) usage();
  
  int option;
  enum { OPT_LUND_STRANGE = 1000, OPT_LUND_DIQUARK, OPT_LUND_DIQUARK_BREAK, OPT_BERTINI_FERMI };
  static struct option longOptions[] = {
    {"lund-strange",       required_argument, 0, OPT_LUND_STRANGE},
    {"lund-diquark",       required_argument, 0, OPT_LUND_DIQUARK},
    {"lund-diquark-break", required_argument, 0, OPT_LUND_DIQUARK_BREAK},
    {"bertini-fermi-scale", required_argument, 0, OPT_BERTINI_FERMI},
    {0, 0, 0, 0}
  };

  while ((option = getopt_long (argc, argv, "t:a:z:d:r:p:e:l:n:x:f:k:yh",
                                longOptions, 0)) != -1)
    switch (option)
    {
      case OPT_LUND_STRANGE:       lundStrange = parseProbability(optarg, "--lund-strange"); break;
      case OPT_LUND_DIQUARK:       lundDiquark = parseProbability(optarg, "--lund-diquark"); break;
      case OPT_LUND_DIQUARK_BREAK: lundDiquarkBreak = parseProbability(optarg, "--lund-diquark-break"); break;
      case OPT_BERTINI_FERMI:
      {
        char *end = 0;
        bertiniFermiScale = strtod(optarg, &end);
        // Geant4's developer-parameter range for the Fermi scale is x0.5 to x2 of the default
        if (end == optarg or *end != '\0' or !(bertiniFermiScale >= 0.5 and bertiniFermiScale <= 2.0))
        {
          std::cerr << "g4hp: --bertini-fermi-scale needs a factor in [0.5, 2], got '" << optarg << "'\n";
          exit(1);
        }
        break;
      }
      case 't': setTarget(optarg); break;
      case 'a': target.A = atof(optarg); break;
      case 'z': target.Z = atoi(optarg); break;
      case 'd': target.density = atof(optarg); break;
      case 'r': target.radius = atof(optarg); break;
      case 'p': beam.particle = optarg; break;
      case 'e': beam.energy = optarg; break;
      case 'l': physicsList = optarg; break;
      case 'n': nEvents = optarg; break;
      case 'x': runNumber = optarg; break;
      case 'f': outputFile = optarg; break;
      case 'k': outputDir = optarg; break;
      case 'y': isConfirmed = true; break;
      case 'h': usage();
      case '?': if (optopt == 'c' or isprint (optopt)) usage();
      default: usage();
    }

  //use default output file name, if not defined by user
  if (!outputFile.length()) outputFile = beam.particle + "_" +
                    beam.energy + "_" + target.name + "_" + physicsList + "_" + runNumber + ".root";

  //if output dir not defined by user, use $G4HP_ROOTDIR
  //or default one if $G4HP_ROOTDIR is not defined
  if (!outputDir.length())
  {
     if (getenv("G4HP_ROOTDIR")) outputDir = getenv("G4HP_ROOTDIR");
     else outputDir = "g4hp_root_files";
  }

  //Bertini Fermi scale: Geant4 reads it from the environment when it first builds its cascade parameters (during
  //the physics construction), as G4NUCMODEL_FERMI_SCALE times the radius scale (default 3.3836/1.2); the default
  //Fermi parameter is 1.932, so a factor f needs f * 1.932 / (3.3836/1.2). main() checks the value Geant4 uses.
  if (bertiniFermiScale > 0)
  {
    if (getenv("G4NUCMODEL_FERMI_SCALE") or getenv("G4NUCMODEL_RAD_SCALE"))
    {
      std::cerr << "g4hp: --bertini-fermi-scale cannot be combined with G4NUCMODEL_FERMI_SCALE or "
                << "G4NUCMODEL_RAD_SCALE in the environment\n";
      exit(1);
    }
    setenv("G4NUCMODEL_FERMI_SCALE", std::to_string(bertiniFermiScale * 1.932 / (3.3836 / 1.2)).c_str(), 1);
  }

  //show summary of simulation setup (unless -y was used)
  if (!isConfirmed) checkConf();

  //created folder for output
  FILE *fp = popen(("mkdir -p " + outputDir).c_str(), "w"); pclose (fp);
}

G4double HPConfig :: parseProbability (const char *arg, const char *name)
{
  char *end = 0;
  G4double value = strtod(arg, &end);
  if (end == arg or *end != '\0' or !(value >= 0.0 and value < 1.0))
  {
    std::cerr << "g4hp: " << name << " needs a probability in [0, 1), got '"
              << arg << "'\n";
    exit(1);
  }
  return value;
}

void HPConfig :: setTarget (const G4String &targetName)
{
  map <G4String, Target> :: iterator it = HPTargets.find(targetName);

  if (it != HPTargets.end()) target = HPTargets[targetName];
  else target.name = targetName;
}

void HPConfig :: usage () const
{
  std::cout << "\nUsage:\n";
  std::cout << "\t -t [target name], e.g. C, Al\n";
  std::cout << "\t -a [mass number]\n";
  std::cout << "\t -z [atomic number]\n";
  std::cout << "\t -d [density] in gm/cm3\n";
  std::cout << "\t -r [radius] in cm, optional (default = 0.3cm)]\n";
  std::cout << "\n \t Note: you do not need to define 'a', 'z' and 'd' \n"
            << "\t if 't' is on the list of predfined targets "
            << "(include/HPTargets.hh)\n\n";
  std::cout << "\t -p [beam particle], e.g. proton\n";
  std::cout << "\t -e [beam energy], in GeV\n";
  std::cout << "\t -l [physics list], optional (default = FTFP_BERT) \n";
  std::cout << "\n\t -n [number of events], optional (default = 100k)\n";
  std::cout << "\n\t -x [run number], optional (default = 1)\n";
  std::cout << "\n\t -f [output ROOT file name], optional "
            << "(default = particle_energy_target_runnumber.root)\n";
  std::cout << "\n\t -k [output directory], optional "
            << "(default = $G4HP_ROOTDIR or pwd/g4hp_root_files)\n";
  std::cout << "\n\t -y to skip checking configuration\n";
  std::cout << "\n\t Lund string fragmentation (FTF lists only; default = Geant4 value):\n"
            << "\t --lund-strange [P(s sbar) per break], Geant4 default 0.12\n"
            << "\t --lund-diquark [P(qq qqbar) per break], Geant4 default 0.07\n"
            << "\t --lund-diquark-break [P(qq -> h + qq')], Geant4 default 0.3\n";
  std::cout << "\n\t Bertini nuclear model:\n"
            << "\t --bertini-fermi-scale [factor on the Fermi momentum of every nuclear zone, 0.5-2], default 1\n\n";

  exit(1);
}

void HPConfig :: checkConf () const
{
  target.print (); beam.print ();
  std::cout << "\nPhysics List = " << physicsList << "\n";
  std::cout << "\nNumber of events = " << nEvents << "\n";
  std::cout << "\nRun number = " << runNumber << "\n";
  if (hasLundOverride())
    std::cout << "\nLund overrides (negative = Geant4 default): strange "
              << lundStrange << ", diquark " << lundDiquark
              << ", diquark break " << lundDiquarkBreak << "\n";
  if (bertiniFermiScale > 0)
    std::cout << "\nBertini Fermi scale factor = " << bertiniFermiScale << "\n";
  std::cout << "\nOutput file = " << outputDir << "/" << outputFile << "\n\n";
  std::cout << "Do you want to proceed ('y' or 'n')? "
            << "[Note: you can avoid this step using '-y' option].\t";

  char proceed;
  do std::cin >> proceed; while (proceed != 'y' and proceed != 'n');

  if (proceed == 'n') exit(2);
}

TTree* HPConfig :: createTree () const
{
  TTree *tree = new TTree ("setup", "Simulation setup");
  tree->Branch ("particle", new std::string(beam.particle));
  tree->Branch ("energy", new double(atof(beam.energy))); 
  tree->Branch ("target", new std::string(target.name));
  tree->Branch ("A", new double(target.A));
  tree->Branch ("Z", new int(target.Z));
  tree->Branch ("density", new double(target.density));
  tree->Branch ("radius", new double(target.radius));
  tree->Branch ("physics", new std::string(physicsList));
  tree->Branch ("nof_events", new int(atoi(nEvents.c_str())));
  tree->Branch ("bertini_angular_as_11_2", new bool(G4HadronicParameters::Instance()->IsBertiniAngularEmissionsAs11_2()));
  tree->Branch ("bertini_nuclei_as_11_2", new bool(G4HadronicParameters::Instance()->IsBertiniNucleiModelAs11_2()));
  //Lund overrides as requested on the command line; -1 = not overridden
  tree->Branch ("lund_strange", new double(lundStrange));
  tree->Branch ("lund_diquark", new double(lundDiquark));
  tree->Branch ("lund_diquark_break", new double(lundDiquarkBreak));
  //Bertini Fermi scale: the factor requested (-1 = not set) and the value Geant4 uses (read back; default 1.932)
  tree->Branch ("bertini_fermi_scale", new double(bertiniFermiScale));
  tree->Branch ("bertini_fermi_momentum_param", new double(G4CascadeParameters::fermiScale()));
  tree->Fill();
  return tree;
}

void Target :: print () const
{
  std::cout << "\nTarget = " << name << "\n";
  std::cout << "A = " << A << "\n";
  std::cout << "Z = " << Z << "\n";
  std::cout << "Density = " << density << "\n";
  std::cout << "Radius = " << radius << "\n";
}

void Beam :: print () const
{
  std::cout << "\nIncident particle = " << particle << "\n";
  std::cout << "Energy = " << energy << "\n";
}
