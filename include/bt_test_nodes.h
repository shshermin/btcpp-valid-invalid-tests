#pragma once
// ============================================================================
// dummy_nodes.h — Minimal BT.CPP node implementations for design-time
//                 error-detection experiments.
//
// These stubs provide just enough behaviour (always SUCCESS) so that
// BT.CPP's factory can instantiate trees from XML and expose any
// structural / semantic errors at load time.
// ============================================================================

#include <iostream>
#include <behaviortree_cpp/bt_factory.h>

// ─────────────────────────────────────────────────────────────────────────────
// Action: Pass  (no-op, always returns SUCCESS)
// ─────────────────────────────────────────────────────────────────────────────
class Pass : public BT::SyncActionNode
{
public:
    Pass(const std::string& name, const BT::NodeConfig& config)
        : BT::SyncActionNode(name, config) {}

    static BT::PortsList providedPorts() { return {}; }

    BT::NodeStatus tick() override {
        return BT::NodeStatus::SUCCESS;
    }
};

// ─────────────────────────────────────────────────────────────────────────────
// Action: PickUpHL  (high-level pick-up stub)
// ─────────────────────────────────────────────────────────────────────────────
class PickUpHL : public BT::SyncActionNode
{
public:
    PickUpHL(const std::string& name, const BT::NodeConfig& config)
        : BT::SyncActionNode(name, config) {}

    static BT::PortsList providedPorts() {
        return {
            BT::InputPort<std::string>("object",   "Object identifier (e.g. plate1, beam1)"),
            BT::InputPort<std::string>("location", "Location identifier (e.g. fp1)"),
            BT::InputPort<std::string>("robot",    "Robot identifier (e.g. r1)")
        };
    }

    BT::NodeStatus tick() override {
        std::string object, location, robot;
        if (!getInput("object",   object))   throw BT::RuntimeError("missing [object]");
        if (!getInput("location", location)) throw BT::RuntimeError("missing [location]");
        if (!getInput("robot",    robot))    throw BT::RuntimeError("missing [robot]");

        std::cout << "[PickUpHL] object=" << object
                  << "  location=" << location
                  << "  robot=" << robot << std::endl;
        return BT::NodeStatus::SUCCESS;
    }
};

// ─────────────────────────────────────────────────────────────────────────────
// Action: PlaceHL  (high-level place stub)
// ─────────────────────────────────────────────────────────────────────────────
class PlaceHL : public BT::SyncActionNode
{
public:
    PlaceHL(const std::string& name, const BT::NodeConfig& config)
        : BT::SyncActionNode(name, config) {}

    static BT::PortsList providedPorts() {
        return {
            BT::InputPort<std::string>("object",   "Object identifier (e.g. plate1, beam1)"),
            BT::InputPort<std::string>("location", "Location identifier (e.g. pr1)"),
            BT::InputPort<std::string>("robot",    "Robot identifier (e.g. r1)")
        };
    }

    BT::NodeStatus tick() override {
        std::string object, location, robot;
        if (!getInput("object",   object))   throw BT::RuntimeError("missing [object]");
        if (!getInput("location", location)) throw BT::RuntimeError("missing [location]");
        if (!getInput("robot",    robot))    throw BT::RuntimeError("missing [robot]");

        std::cout << "[PlaceHL] object=" << object
                  << "  location=" << location
                  << "  robot=" << robot << std::endl;
        return BT::NodeStatus::SUCCESS;
    }
};

// ─────────────────────────────────────────────────────────────────────────────
// Decorator: PlanningService
//   Wraps a subtree that represents the output of a planner.
// ─────────────────────────────────────────────────────────────────────────────
class PlanningService : public BT::DecoratorNode
{
public:
    PlanningService(const std::string& name, const BT::NodeConfig& config)
        : BT::DecoratorNode(name, config) {}

    static BT::PortsList providedPorts() {
        return {
            BT::InputPort<std::string>("planner", "Planner identifier")
        };
    }

    BT::NodeStatus tick() override {
        std::string planner;
        if (getInput("planner", planner)) {
            std::cout << "[PlanningService] planner=" << planner << std::endl;
        }
        return child_node_->executeTick();
    }
};

// ─────────────────────────────────────────────────────────────────────────────
// Decorator: ContextSetter
//   Writes object / location / robot identifiers onto the blackboard,
//   then ticks its single child.
// ─────────────────────────────────────────────────────────────────────────────
class ContextSetter : public BT::DecoratorNode
{
public:
    ContextSetter(const std::string& name, const BT::NodeConfig& config)
        : BT::DecoratorNode(name, config) {}

    static BT::PortsList providedPorts() {
        return {
            BT::InputPort<std::string>("object",    "Object identifier"),
            BT::InputPort<std::string>("loc_pick",  "Pick location identifier"),
            BT::InputPort<std::string>("loc_place", "Place location identifier"),
            BT::InputPort<std::string>("robot",     "Robot identifier")
        };
    }

    BT::NodeStatus tick() override {
        std::string object, loc_pick, loc_place, robot;
        getInput("object",    object);
        getInput("loc_pick",  loc_pick);
        getInput("loc_place", loc_place);
        getInput("robot",     robot);

        auto bb = config().blackboard;
        if (!object.empty())    bb->set<std::string>("object_target",         object);
        if (!loc_pick.empty())  bb->set<std::string>("location_pick_target",  loc_pick);
        if (!loc_place.empty()) bb->set<std::string>("location_place_target", loc_place);
        if (!robot.empty())     bb->set<std::string>("robot_target",          robot);

        return child_node_->executeTick();
    }
};

// ─────────────────────────────────────────────────────────────────────────────
// Decorator: RetryAfterFailure
//   Re-ticks its child up to N times on failure.
//   (Used in APTreeInvalid.xml to exercise error detection.)
// ─────────────────────────────────────────────────────────────────────────────
class RetryAfterFailure : public BT::DecoratorNode
{
public:
    RetryAfterFailure(const std::string& name, const BT::NodeConfig& config)
        : BT::DecoratorNode(name, config) {}

    static BT::PortsList providedPorts() {
        return {
            BT::InputPort<int>("num_attempts", "Maximum number of retry attempts")
        };
    }

    BT::NodeStatus tick() override {
        int max_attempts = 1;
        getInput("num_attempts", max_attempts);

        for (int i = 0; i < max_attempts; ++i) {
            auto status = child_node_->executeTick();
            if (status != BT::NodeStatus::FAILURE) {
                return status;
            }
            haltChild();
        }
        return BT::NodeStatus::FAILURE;
    }
};

// ─────────────────────────────────────────────────────────────────────────────
// Decorator: DynamicSubtree
//   Placeholder for runtime plan injection via the blackboard.
//   Accepts an optional tree_xml or tree_id; loads and ticks the
//   corresponding subtree, falling back to ticking its static child.
// ─────────────────────────────────────────────────────────────────────────────
class DynamicSubtree : public BT::DecoratorNode
{
public:
    DynamicSubtree(const std::string& name, const BT::NodeConfig& config)
        : BT::DecoratorNode(name, config) {}

    static BT::PortsList providedPorts() {
        return {
            BT::InputPort<std::string>("tree_id",  "BehaviorTree ID to load at runtime"),
            BT::InputPort<std::string>("tree_xml", "Inline XML of the plan to load")
        };
    }

    BT::NodeStatus tick() override {
        std::string tree_id, tree_xml;
        getInput("tree_id",  tree_id);
        getInput("tree_xml", tree_xml);

        // Attempt to load from inline XML
        if (!tree_xml.empty()) {
            auto* factory = config().blackboard->get<BT::BehaviorTreeFactory*>("bt_factory");
            if (factory) {
                try {
                    auto sub = factory->createTreeFromText(tree_xml);
                    sub.tickWhileRunning();
                    return BT::NodeStatus::SUCCESS;
                } catch (const std::exception& e) {
                    std::cerr << "[DynamicSubtree] XML load failed: "
                              << e.what() << std::endl;
                }
            }
        }

        // Attempt to load by registered tree ID
        if (!tree_id.empty()) {
            auto* factory = config().blackboard->get<BT::BehaviorTreeFactory*>("bt_factory");
            if (factory) {
                try {
                    auto sub = factory->createTree(tree_id);
                    return sub.rootNode()->executeTick();
                } catch (const std::exception& e) {
                    std::cerr << "[DynamicSubtree] tree_id load failed: "
                              << e.what() << std::endl;
                }
            }
        }

        // Fall back to static child defined in XML
        return child_node_->executeTick();
    }
};


