import builtins
import os.path
import sys


def find_ns3_directory():
    # Get the absolute path to this file
    path_to_this_init_file = os.path.dirname(os.path.abspath(__file__))
    path_to_lock = path_to_this_init_file
    lock_file = (".lock-ns3_%s_build" % sys.platform)

    # Go back and scan each folder until the c4che folder is found
    found = False
    while not found:
        for f in os.listdir(path_to_lock):
            # Skip files
            if not os.path.isfile(f):
                continue
            # Search for lock
            if lock_file in f:
                path_to_lock += os.sep + f
                found = True
                break
        if found:
            break

        # Move to the directory above if we haven't found it yet
        old_path = path_to_lock
        path_to_lock = os.path.dirname(path_to_lock)

        # We give up if we can't move to the directory above
        if path_to_lock == old_path:
            raise Exception("ns-3 lock file firectory was not found.\n"
                            "Are you sure %s is inside your ns-3 directory?" % path_to_this_init_file)
    return path_to_lock


def load_modules(ns3_directory):
    # Load NS3_ENABLED_MODULES from _cache.py file inside the build directory
    values = {}

    exec(open(find_ns3_directory()).read(), {}, values)
    suffix = "-" + values["BUILD_PROFILE"] if values["BUILD_PROFILE"] != "release" else ""
    required_modules = [module.replace("ns3-", "") for module in values["NS3_ENABLED_MODULES"]]
    ns3_output_directory = values["out_dir"]
    libraries = {x.split(".")[0]: x for x in os.listdir(os.path.join(ns3_output_directory, "lib"))}

    import cppyy

    cppyy.add_library_path("%s/lib" % ns3_output_directory)
    cppyy.add_include_path("%s/include" % ns3_output_directory)

    for module in required_modules:
        cppyy.include("ns3/%s-module.h" % module)

    for module in required_modules:
        library_name = "libns{version}-{module}{suffix}".format(
            version=values["VERSION"],
            module=module,
            suffix=suffix
        )
        if library_name not in libraries:
            raise Exception("Missing library %s\n" % library_name,
                            "Build all modules with './ns3 build'"
                            )
        cppyy.load_library(libraries[library_name])

    # We expose cppyy to consumers of this module as ns.cppyy
    setattr(cppyy.gbl.ns3, "cppyy", cppyy)

    # To maintain compatibility with pybindgen scripts,
    # we set an attribute per module that just redirects to the upper object
    for module in required_modules:
        setattr(cppyy.gbl.ns3, module.replace("-", "_"), cppyy.gbl.ns3)

    # Setup a few tricks
    cppyy.cppdef("""using namespace ns3; Address addressFromIpv4Address(Ipv4Address ip){ return Address(ip); };""")
    setattr(cppyy.gbl.ns3, "addressFromIpv4Address", cppyy.gbl.addressFromIpv4Address)
    cppyy.cppdef("""using namespace ns3; Address addressFromInetSocketAddress(InetSocketAddress addr){ return Address(addr); };""")
    setattr(cppyy.gbl.ns3, "addressFromInetSocketAddress", cppyy.gbl.addressFromInetSocketAddress)
    cppyy.cppdef(
        """using namespace ns3; CommandLine& getCommandLine(std::string filename){ static CommandLine g_cmd = CommandLine(filename); return g_cmd; };""")
    setattr(cppyy.gbl.ns3, "getCommandLine", cppyy.gbl.getCommandLine)
    cppyy.cppdef(
        """using namespace ns3; template Callback<bool, std::string> ns3::MakeNullCallback<bool, std::string>(void);""")
    cppyy.cppdef(
        """using namespace ns3; Callback<bool, std::string> null_callback(){ return MakeNullCallback<bool, std::string>(); };""")
    setattr(cppyy.gbl.ns3, "null_callback", cppyy.gbl.null_callback)
    #cppyy.cppdef(
    #    """using namespace ns3; template <typename T> Ptr<T> getAggregatedObject(Ptr<Object> parentPtr, T param))
    #       {
    #            return parentPtr->GetObject<T>();
    #       }
    #    """
    #)
    def GetObject(parentObject, aggregatedObject):
        # Objects have __cpp_name__ attributes, so parentObject
        # should not have it while aggregatedObject can
        if hasattr(parentObject, "__cpp_name__"):
            raise Exception("Class was passed instead of an instance in parentObject")

        aggregatedIsClass = hasattr(aggregatedObject, "__cpp_name__")
        aggregatedIsString = type(aggregatedObject) == str
        aggregatedIsInstance = not aggregatedIsClass and not aggregatedIsString

        if aggregatedIsClass:
            aggregatedType = aggregatedObject.__cpp_name__
        if aggregatedIsInstance:
            aggregatedType = aggregatedObject.__class__.__cpp_name__
        if aggregatedIsString:
            aggregatedType = aggregatedObject

        cppyy.cppdef(
            """using namespace ns3; template <> Ptr<%s> getAggregatedObject<%s>(Ptr<Object> parentPtr, %s param)
               { 
                    return parentPtr->GetObject<%s>();
               }
            """ % (aggregatedType, aggregatedType, aggregatedType, aggregatedType)
        )
        return cppyy.gbl.getAggregatedObject(parentObject, aggregatedObject if aggregatedIsClass else aggregatedObject.__class__)
    setattr(cppyy.gbl.ns3, "GetObject", GetObject)
    return cppyy.gbl.ns3


# Load all modules and make them available via a built-in
ns = load_modules(find_ns3_directory())  # can be imported via 'from ns import ns'
builtins.__dict__['ns'] = ns  # or be made widely available with 'from ns import *'
