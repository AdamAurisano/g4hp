
#include "G4RunManager.hh"
#include "G4UImanager.hh"
#include "G4UIterminal.hh"
#include "G4UItcsh.hh"
#include "Randomize.hh"
#include <cmath>

#include "HPDetectorConstruction.hh"

#include "G4PhysListFactory.hh"
#include "G4HadronicParameters.hh"
#include "G4CascadeParameters.hh"
#include "G4HadronicInteractionRegistry.hh"
#include "G4VLongitudinalStringDecay.hh"

#include "HPPrimaryGeneratorAction.hh"

#include "HPRunAction.hh"
#include "HPEventAction.hh"
#include "HPStackingAction.hh"
#include "HPTrackingAction.hh"
#include "HPConfig.hh"

#include <iostream>
#include <fstream>

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

int main(int argc,char** argv) {
  HPConfig config (argc, argv);
  
  //choose the Random engine
  CLHEP::HepRandom::setTheEngine(new CLHEP::RanecuEngine());
  
  //Construct the default run manager
  G4RunManager * runManager = new G4RunManager();
  
  //set mandatory initialization classes
  runManager->SetUserInitialization(new HPDetectorConstruction(config.getTarget()));
  
  G4PhysListFactory factory;
  G4VModularPhysicsList *phys = 0;
  if(factory.IsReferencePhysList(config.getphysicsList())){
    if (config.getphysicsList() == "FTFP_BERT") {
      G4HadronicParameters::Instance()->SetBertiniAs11_2(true);
    }
    phys = factory.GetReferencePhysList(config.getphysicsList());
  }
  else {
    G4cout << "Couldn't find physics list name " << config.getphysicsList() << G4endl;
    G4cout << "Exiting" << G4endl;
    exit(0);
  }
  runManager->SetUserInitialization(phys); 
  
  runManager->SetUserAction(new HPPrimaryGeneratorAction());
  
  //set user action classes
  runManager->SetUserAction(new HPRunAction(config));
  runManager->SetUserAction(new HPEventAction());
  runManager->SetUserAction(new HPStackingAction());
  runManager->SetUserAction(new HPTrackingAction());
  
  // get the pointer to the UI manager and set verbosities
  G4UImanager* UI = G4UImanager::GetUIpointer();
  
  UI->ApplyCommand("/control/verbose 0");
  UI->ApplyCommand("/run/verbose 0");
  UI->ApplyCommand("/tracking/verbose 0");
  UI->ApplyCommand("/testhadr/Update");
  UI->ApplyCommand("/run/initialize");

  // Bertini Fermi scale (janus-flux decision 0022): HPConfig set the environment before the physics was built; check
  // that Geant4 took it (std::to_string keeps 6 decimals, hence the tolerance)
  if (config.getBertiniFermiScale() > 0) {
    const G4double want = config.getBertiniFermiScale() * 1.932, got = G4CascadeParameters::fermiScale();
    if (std::abs(got - want) > 1e-5 * want) {
      G4cerr << "g4hp: Bertini Fermi parameter is " << got << ", expected " << want << G4endl;
      exit(1);
    }
    G4cout << "g4hp: Bertini Fermi scale x" << config.getBertiniFermiScale() << " (parameter " << got << ")" << G4endl;
  }

  // Lund string-fragmentation overrides. FTF fragments all strings with one
  // G4LundStringFragmentation shared through the hadronic interaction registry
  // (G4ExcitedStringDecay looks it up by name), so setting it here, after the
  // physics is built and before the first event, changes every FTF string.
  if (config.hasLundOverride()) {
    G4HadronicInteraction* model =
      G4HadronicInteractionRegistry::Instance()->FindModel("LundStringFragmentation");
    G4VLongitudinalStringDecay* lund = dynamic_cast<G4VLongitudinalStringDecay*>(model);
    if (!lund) {
      G4cerr << "g4hp: --lund-* given but physics list " << config.getphysicsList()
             << " has no shared LundStringFragmentation (no FTF model)" << G4endl;
      exit(1);
    }
    // StrangeSuppress is P(u) = P(d) = (1 - P(s sbar))/2
    if (config.getLundStrange() >= 0)
      lund->SetStrangenessSuppression((1.0 - config.getLundStrange())/2.0);
    if (config.getLundDiquark() >= 0)
      lund->SetDiquarkSuppression(config.getLundDiquark());
    if (config.getLundDiquarkBreak() >= 0)
      lund->SetDiquarkBreakProbability(config.getLundDiquarkBreak());
    if (config.getphysicsList().compare(0, 3, "FTF") != 0)
      G4cout << "g4hp: WARNING: " << config.getphysicsList() << " is not an FTF list; the"
             << " Lund overrides reach only the energies where it uses FTF" << G4endl;
    G4cout << "g4hp: Lund overrides applied (negative = Geant4 default): strange "
           << config.getLundStrange() << ", diquark " << config.getLundDiquark()
           << ", diquark break " << config.getLundDiquarkBreak() << G4endl;
  }
  
  UI->ApplyCommand("/random/setSeeds " + config.getBeam().energy + " "
                   + config.getRunNumber());
  UI->ApplyCommand("/gun/particle " + config.getBeam().particle);
  UI->ApplyCommand("/gun/energy " + config.getBeam().energy + " GeV");
  UI->ApplyCommand("/run/beamOn " + config.getNevents());
  
  UI->ApplyCommand("/control/execute");
  
  delete runManager;
  return 0;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
