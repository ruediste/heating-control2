import {
  createBrowserRouter,
  Link,
  RouterProvider,
  useLocation,
} from "react-router";
import { WifiPage } from "./system/WifiConfig";
import { SystemStatus } from "./system/SystemStatus";
import { ToastContainer } from "react-toastify";
import { Container, Navbar, Nav } from "react-bootstrap";
import { Home } from "./Home";

interface NavEntry {
  title: string;
  path: string;
  component: React.ReactNode;
}

const navEntries: NavEntry[] = [
  { title: "Home", path: "/", component: <Home /> },
  // { title: "Log", path: "/log", component: <LogViewer /> },
  // { title: "GUI", path: "/gui", component: <GuiDisplay /> },
  { title: "Wifi", path: "/wifiConfig", component: <WifiPage /> },
  {
    title: "System Status",
    path: "/systemStatus",
    component: <SystemStatus />,
  },
];

const router = createBrowserRouter(
  navEntries.map((e) => ({
    path: e.path,
    element: (
      <>
        <Navigation />
        {e.component}
      </>
    ),
  }))
);

function Navigation() {
  const location = useLocation();
  return (
    <Navbar expand="lg" className="bg-body-tertiary">
      <Container fluid>
        <Navbar.Brand as={Link} to="/">
          Heating Control
        </Navbar.Brand>
        <Navbar.Toggle aria-controls="basic-navbar-nav" />
        <Navbar.Collapse id="basic-navbar-nav">
          <Nav className="me-auto">
            {navEntries.map((e, idx) => (
              <Nav.Link
                key={idx}
                as={Link}
                to={e.path}
                className={location.pathname === e.path ? " active" : ""}
              >
                {e.title}
              </Nav.Link>
            ))}
          </Nav>
        </Navbar.Collapse>
      </Container>
    </Navbar>
  );
}
function App() {
  return (
    <>
      <RouterProvider router={router} />
      <ToastContainer />
    </>
  );
}

export default App;
