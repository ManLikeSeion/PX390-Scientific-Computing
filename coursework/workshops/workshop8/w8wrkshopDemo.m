% Plots stationary numerical solution of the heat equation
%
% Load the data file. Make sure you include the full path to a file
% if it is not in the directory where you run Matlab
fn = 'C:\Users\44787\Documents\teaching\PX390\year2022-23\Workshops\bandu.dat';
dat = load(fn);
% Copy data from each column to a separate vector
x = dat(:,1); T = dat(:,2);
%% Plot solutions
figure;
plot(x, T, 'k','LineWidth', 1);
xlabel('Position x'); ylabel('T(x)');
