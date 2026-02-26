// ============================================================================
// main.cpp — Load a BehaviorTree XML file through BT.CPP and report any
//            errors detected at design time (tree-creation time).
//
// Usage:
//   bt_error_check <xml_file>          # default: APTree.xml
//   bt_error_check APTreeInvalid.xml   # expect design-time errors
// ============================================================================

#include <behaviortree_cpp/bt_factory.h>
#include <fstream>
#include <iostream>
#include "bt_test_nodes.h"

int main(int argc, char** argv)
{
    const std::string xml_path = (argc > 1) ? argv[1] : "APTree.xml";

    // ── 1. Read XML from file ────────────────────────────────────────────
    std::ifstream ifs(xml_path);
    if (!ifs) {
        std::cerr << "ERROR: cannot open " << xml_path << std::endl;
        return 1;
    }
    const std::string xml(
        (std::istreambuf_iterator<char>(ifs)),
         std::istreambuf_iterator<char>());

    // ── 2. Register every custom node type used by the XML models ────────
    BT::BehaviorTreeFactory factory;

    factory.registerNodeType<Pass>("Pass");
    factory.registerNodeType<PickUpHL>("PickUpHL");
    factory.registerNodeType<PlaceHL>("PlaceHL");
    factory.registerNodeType<PlanningService>("PlanningService");
    factory.registerNodeType<ContextSetter>("ContextSetter");
    factory.registerNodeType<DynamicSubtree>("DynamicSubtree");
    factory.registerNodeType<RetryAfterFailure>("RetryAfterFailure");

    // ── 3. Attempt to create the tree (design-time validation) ───────────
    BT::Tree tree;
    try {
        tree = factory.createTreeFromText(xml);
    } catch (const std::exception& e) {
        std::cerr << "DESIGN-TIME ERROR in " << xml_path << ":\n"
                  << "  " << e.what() << std::endl;
        return 2;
    }

    std::cout << "Tree loaded successfully from " << xml_path << std::endl;

    // ── 4. Seed blackboard values expected by APTree.xml ─────────────────
    auto bb = tree.rootBlackboard();
    bb->set<std::string>("object_target",         "plate1");
    bb->set<std::string>("location_pick_target",  "fp1");
    bb->set<std::string>("location_place_target", "pr1");
    bb->set<std::string>("robot_target",          "r1");
    bb->set("bt_factory", &factory);

    // ── 5. Tick the tree ─────────────────────────────────────────────────
    std::cout << "\n=== Executing tree ===" << std::endl;
    tree.tickWhileRunning();
    std::cout << "=== Done ===" << std::endl;

    return 0;
}
